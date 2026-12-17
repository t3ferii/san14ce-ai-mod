// 고용무장 편집기: the rules and the settings text of src/hire_model.h. Mock check only (no game memory, no window).
#include "../src/hire_model.h"
#include <windows.h>
#include <cstdio>
#include <map>
#include <set>
using namespace hire_model;
static int failures=0,checks=0;
static void expect(bool ok,const char *what,long long a=0,long long b=0) {++checks;if(!ok && ++failures<30)std::printf("FAIL %s (%lld %lld)\n",what,a,b);}
static bool was_eligible(int id,int kind,bool woman) {   // the rule before hire1217-23: one list, the type only through the trait's class
    const int c=original_class(id);return c==0 || c==9 || (c==5?woman && kind>=2:c==6?woman:c==kind);
}
static void set_all(Config &c,int id,int v) {for(auto &y:c.on)y[id]=static_cast<unsigned char>(v);}
int main() {
    const Config d;
    {std::set<int> n;for(int y=0;y<kTypes;++y)for(int i=1;i<kTraits;++i)if(d.on[y][i])n.insert(i);expect(n.size()==66,"66 traits on",static_cast<long long>(n.size()));}
    for(int y=0;y<kTypes;++y)expect(traits_original(d,y),"default = original",y);
    expect(stats_original(d) && d.resign,"default = original");
    {const Text t=write(d);expect(t.count.empty() && t.on.empty() && t.off.empty() && t.prob.empty() && t.stats.empty(),"default writes nothing");}
    expect(same(read(Text{},true),d),"empty text = original");
    {   // original distribution of the count and the dice
        std::map<int,int> n;std::map<int,int> seen;const int kRuns=60000;
        for(int i=0;i<kRuns;++i) {
            int out[3]={};const int got=roll_traits(d,1+i%4,(i/4)%2!=0,static_cast<uint32_t>(i)*7919u+13u,out);++n[got];
            for(int k=0;k<got;++k) {
                ++seen[out[k]];
                expect(d.on[i%4][out[k]] && was_eligible(out[k],1+i%4,(i/4)%2!=0),"trait from the pool of the type",out[k],i);
                for(int j=0;j<k;++j)expect(out[j]!=out[k] && !conflict(out[j],out[k]),"no pair twice",out[j],out[k]);
            }
        }
        expect(n[0]==0 && n[1]>kRuns*20/100 && n[1]<kRuns*22/100 && n[2]>kRuns*59/100 && n[2]<kRuns*61/100,"21 / 60 / 19",n[1],n[2]);
        expect(seen.size()==66,"every original trait comes up",static_cast<long long>(seen.size()));
        expect(seen[91]*100<seen[123]*70 && seen[91]*100>seen[123]*45,"지리 about half of 위무",seen[91],seen[123]);
    }
    {   // classes
        const auto gives=[&](int id,int kind,bool woman) {return d.on[kind-1][id] && (woman || !woman_only(id));};
        expect(gives(96,1,true) && !gives(96,1,false) && !gives(23,1,true) && gives(23,2,true) && gives(25,4,false) && !gives(1,2,false),"classes");
        for(int id=1;id<kTraits;++id)for(int kind=1;kind<=4;++kind)for(int w=0;w<2;++w)if(original_class(id))expect(gives(id,kind,w!=0)==was_eligible(id,kind,w!=0),"the original pool of each type",id,kind);
    }
    {   // a text of before hire1217-23 (one list for all): the same pool and the same dice as then
        Text t;t.count=L"35,56,9";t.on=L"4,5,200,355";t.off=L"32,1,96";t.prob=L"1:50,5:75,195:90";
        const Config c=read(t,true);
        for(int id=1;id<kTraits;++id)for(int kind=1;kind<=4;++kind)for(int w=0;w<2;++w) {
            const bool on=id==4 || id==5 || id==200 || id==355 || (original_class(id) && id!=32 && id!=1 && id!=96);
            expect((c.on[kind-1][id] && (w || !woman_only(id)))==(on && was_eligible(id,kind,w!=0)),"old text, pool",id,kind);
            expect(c.prob[kind-1][id]==(id==1?50:id==5?75:id==195?90:original_prob(id)),"old text, dice",id,kind);
        }
        const Text back=write(c);expect(back.on==t.on && back.off==L"1,32,96" && back.prob==t.prob && back.count==t.count,"written back as it was");
    }
    {   // one type alone
        Config c;c.on[3][1]=1;c.on[0][1]=0;c.on[2][200]=1;c.prob[3][64]=20;
        const Text t=write(c);expect(t.on==L"4:1,3:200" && t.off==L"1:1" && t.prob==L"4:64:20","type:trait forms");
        expect(same(c,read(t,true)),"one type, round trip");
        expect(traits_original(c,1) && !traits_original(c,0) && !traits_original(c,2) && !traits_original(c,3),"the other types stay the game's own");
        Config only;memset(only.on,0,sizeof(only.on));only.on[1][200]=1;int out[3];
        for(int i=0;i<200;++i)for(int kind=1;kind<=4;++kind) {const int got=roll_traits(only,kind,false,static_cast<uint32_t>(i),out);expect(got==(kind==2?1:0) && (!got || out[0]==200),"only its own type",kind,got);}
        only.on[0][96]=1;only.prob[0][96]=100;for(int i=0;i<200;++i)expect(roll_traits(only,1,false,static_cast<uint32_t>(i),out)==0 && roll_traits(only,1,true,static_cast<uint32_t>(i),out)==1,"women only stays",i);
        copy_traits(c,3);for(int y=0;y<kTypes;++y)expect(!memcmp(c.on[y],c.on[3],kTraits) && !memcmp(c.prob[y],c.prob[3],kTraits),"the same for all four",y);
        expect(same(c,read(write(c),true)),"copied, round trip");
    }
    {   // the longest text goes through the ini file itself (hire_settings.h reads 32768 letters)
        Config c;for(int y=0;y<kTypes;++y)for(int i=1;i<kTraits;++i) {c.on[y][i]=static_cast<unsigned char>((i+y)%4?1:0);c.prob[y][i]=static_cast<unsigned char>(10+((i+y*7)%80));}
        const Text t=write(c);expect(t.on.size()<32000 && t.off.size()<32000 && t.prob.size()<32000,"fits",static_cast<long long>(t.prob.size()));
        wchar_t dir[MAX_PATH],path[MAX_PATH];GetTempPathW(MAX_PATH,dir);GetTempFileNameW(dir,L"hir",0,path);
        std::wstring back(32768,L'\0');
        expect(WritePrivateProfileStringW(L"hire_editor",L"traits_prob",t.prob.c_str(),path)!=0,"ini write");
        back.resize(GetPrivateProfileStringW(L"hire_editor",L"traits_prob",L"",&back[0],static_cast<DWORD>(back.size()),path));DeleteFileW(path);
        expect(back==t.prob && same(c,read(t,true)),"ini round trip",static_cast<long long>(back.size()));
    }
    {   // conflicts: an added pool of one group gives one trait
        Config c;memset(c.on,0,sizeof(c.on));for(int i=69;i<=76;++i)set_all(c,i,1);c.count[0]=0;c.count[1]=0;c.count[2]=100;
        for(int i=0;i<2000;++i) {int out[3];const int got=roll_traits(c,1,false,static_cast<uint32_t>(i),out);
            expect(got>=1,"one at least",got);for(int a=0;a<got;++a)for(int b=0;b<a;++b)expect(!conflict(out[a],out[b]),"group",out[a],out[b]);}
        memset(c.on,0,sizeof(c.on));int out[3];expect(roll_traits(c,1,false,5,out)==0,"empty pool = no trait");
        set_all(c,200,1);for(auto &y:c.prob)y[200]=0;expect(roll_traits(c,1,false,5,out)==0,"0 % never");
    }
    {   // abilities stay inside and reach both ends
        Config c;set_stat(c,0,1,true,90);
        std::set<int> got;for(int i=0;i<20000;++i) {int v[5];roll_stats(c,1,static_cast<uint32_t>(i)*31u,v);got.insert(v[1]);
            for(int s=0;s<5;++s)expect(v[s]>=c.lo[0][s] && v[s]<=c.hi[0][s],"range",s,v[s]);}
        expect(*got.begin()==55 && *got.rbegin()==90 && !stats_original(c),"55..90",*got.begin(),*got.rbegin());
        set_stat(c,0,1,false,95);expect(c.lo[0][1]==95 && c.hi[0][1]==95,"the other end follows");
        set_stat(c,0,1,true,0);expect(c.lo[0][1]==1 && c.hi[0][1]==1,"1 at least");
    }
    for(int m=0;m<kMarks;++m)for(int v=-5;v<=105;++v) {   // the marks: 100 together, none passes a neighbour, the others stay
        Config c;set_mark(c,0,10);const int was[kMarks]={mark(c,0),mark(c,1),mark(c,2)},low=m?was[m-1]:0,high=m<2?was[m+1]:100;
        set_mark(c,m,v);
        for(int k=0;k<kMarks;++k)expect(mark(c,k)==(k!=m?was[k]:v<low?low:v>high?high:v),"marks",m,v);
        expect(c.count[0]+c.count[1]+c.count[2]+c.count[3]==100,"100 together",m,v);
    }
    {Config c;set_mark(c,1,20);set_mark(c,2,70);expect(c.count[3]==0 && c.count[0]==20 && c.count[1]==50 && c.count[2]==30 && write(c).count==L"20,50,30","user's 20 / 50 / 30, three numbers");
        expect(read(write(c),true).count[1]==50,"three numbers read");
        set_mark(c,0,5);expect(write(c).count==L"15,50,30,5" && same(c,read(write(c),true)),"none: a fourth number");}
    {   // none at all for everybody; a quarter
        Config c;set_mark(c,2,100);set_mark(c,1,100);set_mark(c,0,100);int out[3];
        for(int i=0;i<500;++i)expect(roll_traits(c,1+i%4,false,static_cast<uint32_t>(i)*31u,out)==0,"all without traits",i);
        Config q;set_mark(q,1,30);set_mark(q,0,25);int none=0;for(int i=0;i<20000;++i)none+=roll_traits(q,1+i%4,false,static_cast<uint32_t>(i)*7919u+5u,out)==0;
        expect(none>4700 && none<5300,"a quarter without traits",none);
    }
    {   // which mark a drag takes
        Config c;expect(pick_mark(c,2,0)==0 && pick_mark(c,22,0)==1 && pick_mark(c,99,0)==2,"nearest");
        set_mark(c,0,21);expect(pick_mark(c,21,0)==-1 && pick_mark(c,21,1)==1 && pick_mark(c,21,-1)==0,"two on one place");
        Config e;set_mark(e,2,100);set_mark(e,1,100);set_mark(e,0,100);expect(pick_mark(e,100,-1)==0,"all at the end: the first goes back");
        Config f;set_mark(f,1,0);set_mark(f,2,0);expect(pick_mark(f,0,1)==2,"all at the start: the last goes on");
    }
    for(int a=0;a<=100;a+=5)for(int b=a;b<=100;b+=5)for(int c=b;c<=100;c+=5) {
        int x[3]={76+11*a,76+11*b,76+11*c};spread(x,80,66,1186);
        expect(x[0]>=66 && x[1]-x[0]>=80 && x[2]-x[1]>=80 && x[2]<=1186,"numbers apart",a*10000+b*100+c,x[0]);
    }
    {   // round trip
        Config c;c.on[0][1]=0;c.on[1][200]=1;c.prob[1][200]=35;c.prob[3][91]=100;c.prob[2][300]=5;set_mark(c,2,50);set_stat(c,3,4,true,77);c.resign=false;
        const Config r=read(write(c),false);
        expect(same(c,r) && !r.on[0][1] && r.on[1][200] && !r.on[0][200] && r.prob[1][200]==35 && r.prob[0][200]==100 && r.prob[3][91]==100 && r.prob[0][91]==51 && r.count[2]==50 && r.hi[3][4]==77 && !r.resign,"round trip");
        expect(!traits_original(c,0) && !stats_original(c),"changed");
        Config o;o.prob[0][300]=5;expect(traits_original(o,0),"the die of a trait that is off changes nothing");
        Config e;for(int i=1;i<kTraits;++i)set_all(e,i,1);expect(same(read(write(e),true),e) && write(e).on.size()<8000,"every trait on fits the read buffer");
    }
    {   // damaged text
        Text t;t.count=L"50,50,50";t.on=L"0,999,5:7,0:8,1:2:3,-3,17";t.prob=L"91:500,5:64:20,64:20:1:1,65:40";t.stats=L"9:1:1:2,1:1:80:20,1:2:60:70";
        const Config c=read(t,true);
        expect(c.count[0]==21 && !c.on[0][0] && !c.on[0][7] && !c.on[0][8] && !c.on[0][2] && !c.on[0][3] && c.prob[0][91]==51 && c.prob[0][64]==66 && c.prob[3][65]==40 && c.lo[0][0]==55 && c.lo[0][1]==60 && c.hi[0][1]==70,"bad groups are skipped");
    }
    expect(room(3,10,7)==3 && room(5,10,8)==2 && room(5,10,12)==-2 && room(0,10,2)==0 && room(-4,10,14)==-4,"room");
    {Config c;expect(!front_traits_gone(c),"front");for(int i:{96,23,154,117})set_all(c,i,0);expect(front_traits_gone(c),"front gone");c.on[3][154]=1;expect(!front_traits_gone(c),"one type is enough");}
    {Config c;merge(c.on[0],{1,20,200},{200});expect(!c.on[0][1] && !c.on[0][20] && c.on[0][200] && !c.on[1][200] && c.on[0][26]==d.on[0][26],"a filtered list keeps the rest");}
    std::printf("hire model: checks=%d failures=%d\n",checks,failures);
    return failures?1:0;
}
