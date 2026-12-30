// 조타 성 점검(audit1226-24): 모드의 계산(src/river_castles.h)을 그대로 불러, 시나리오 파일의 지도에서 어느 성이 조타 배를 내보내는지 보인다. helm_castles.py가 부른다.
//   helm_castles <바탕.txt> <시나리오.s14scn>…   바탕.txt: 칸마다 「지형 지역」 48,400줄, 지역 수, 지역마다 「성 가운데칸 이름」   |   helm_castles --table <바탕.txt>: src/river_castles_table.inl
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
#include "../../src/scenario_editor_model.h"
#ifdef HELM_TABLE_MAKE
#include <algorithm>
#else
#include "../../src/river_castles.h"
#endif
constexpr unsigned N=sedit::HexCount;
struct Region {unsigned city=0,cell=N,kind=0;std::string name;};
struct Map {std::vector<uint8_t> t;std::vector<Region> r;std::map<unsigned,std::string> name;};
static std::string slurp(const wchar_t *p) {FILE *f=nullptr;_wfopen_s(&f,p,L"rb");std::string s;if(!f)return s;char b[65536];size_t n;while((n=fread(b,1,sizeof b,f))>0)s.append(b,n);fclose(f);return s;}
static std::string u8(const wchar_t *w) {char b[1024];WideCharToMultiByte(CP_UTF8,0,w,-1,b,sizeof b,nullptr,nullptr);return b;}
static bool load(const wchar_t *p,Map &m) {
    FILE *f=nullptr;if(_wfopen_s(&f,p,L"r") || !f)return false;
    m.t.resize(N);m.r.assign(502,{});int a,b;for(unsigned i=0;i<N;++i) {if(fscanf_s(f,"%d %d",&a,&b)!=2)return false;m.t[i]=static_cast<uint8_t>(a);}
    int n;if(fscanf_s(f,"%d",&n)!=1 || n>502)return false;
    for(int i=0;i<n;++i) {char w[256];if(fscanf_s(f,"%d %d %255s",&a,&b,w,256u)!=3)return false;m.r[i]={static_cast<unsigned>(a),static_cast<unsigned>(b),static_cast<unsigned>(b)<N?m.t[b]:0u,w};}
    fclose(f);for(const Region &r:m.r)if(r.cell<N && r.kind==16 && r.city<=51)m.name[r.city]=r.name;
    return true;
}
#ifdef HELM_TABLE_MAKE
static int dist(unsigned a,unsigned b) {return static_cast<int>(sedit::hex_distance(a,b));}
int wmain(int c,wchar_t **v) {
    Map m;if(c<2 || !load(v[1],m))return 2;
    for(const unsigned id:{28u,25u,13u,35u,32u,36u,37u})for(const Region &r:m.r)if(r.city==id && r.cell<N && m.t[r.cell]==16) {
        unsigned w[6]={};for(unsigned h=0;h<N;++h)if((m.t[h]==14 || m.t[h]==24) && dist(r.cell,h)<=15) {
            const int dx=static_cast<int>(h%220)-static_cast<int>(r.cell%220),dy=static_cast<int>(h/220)-static_cast<int>(r.cell/220);++w[(dx<0?0:3)+(dy<-5?0:dy<=5?1:2)];}
        printf("    {%u,%u,{%u,%u,%u,%u,%u,%u}},\n",id,r.cell,w[0],w[1],w[2],w[3],w[4],w[5]);
    }
    return 0;
}
#else
static std::vector<river_castles::Castle> castles(const Map &m) {std::vector<river_castles::Castle> v;for(const Region &r:m.r)if(r.city && r.cell<N && r.kind==16)v.push_back({r.city,r.cell});return v;}
static std::vector<river_castles::Port> ports(const Map &m) {std::vector<river_castles::Port> v;for(const Region &r:m.r)if(r.city && r.cell<N && r.kind==18)v.push_back({r.city,r.cell});return v;}
static bool show(const std::string &title,const Map &m,const std::vector<sedit::Op> &ops) {
    static uint8_t rank[river_castles::Bases],closed[river_castles::Bases];river_castles::Written w;sedit::river_table(ops,rank,closed,w.helped);w.castle=rank;w.closed=closed;
    const auto at=[&](unsigned h){return static_cast<unsigned>(m.t[h]);};const auto cs=castles(m);const auto ps=ports(m);const auto r=river_castles::choose(at,cs,ps,w);
    printf("%s | %s | 성 %zu, 조타 성 %u\n",title.c_str(),r.original?"원작 지도(표 그대로)":r.written?"파일에 적은 성":"새 지도(규칙)",cs.size(),r.n);
    const auto name=[&](unsigned id){const auto i=m.name.find(id);return (i==m.name.end()?std::string("?"):i->second)+"("+std::to_string(id)+")";};
    const auto seen=river_castles::count(at,cs,ps);
    for(unsigned i=0;i<r.n;++i)for(const auto &s:seen)if(s.id==r.id[i])printf("  %u. %s 항구 %u, 물 %u, 마주 보는 항구 %u%s%s\n",i+1,name(s.id).c_str(),s.ports,s.water,s.facing,r.helped==s.id?", 도움받음":"",s.ports?"":"  ← 큰 물의 항구가 없음");
    for(unsigned c=1;c<river_castles::Bases;++c)if(r.closed[c])printf("  들어가지 않는 강: %s\n",name(c).c_str());
    unsigned facing=0;for(const auto &s:seen)facing+=r.rank[s.id] && s.facing;
    printf("  강 건너편에 다른 성의 항구가 있는 조타 성 %u곳%s\n",facing,!r.n?"  ← 큰 강이 없어 조타 요격은 쉰다":!facing?"  ← 마주 볼 항구가 없다":"");
    return true;
}
int wmain(int c,wchar_t **v) {
    SetConsoleOutputCP(CP_UTF8);Map o;if(c<2 || !load(v[1],o)) {printf("바탕을 못 읽음\n");return 2;}
    if(c==2)show("원작 지도",o,{});
    for(int i=2;i<c;++i) {
        sedit::Scenario s;unsigned lost=0;const std::wstring path=v[i];const std::string title=u8(path.substr(path.find_last_of(L"\\/")+1).c_str());
        if(!sedit::parse_scenario(slurp(v[i]),s,&lost)) {printf("%s | 못 읽음\n",title.c_str());return 3;}
        Map m=o;std::map<unsigned,std::wstring> words;
        for(const auto &p:s.edits.ops) {using K=sedit::OpKind;
            if(p.kind==K::Terrain && p.a<N)m.t[p.a]=static_cast<uint8_t>(p.b);
            else if(p.kind==K::AreaBase && p.a<502)m.r[p.a].city=p.b;
            else if(p.kind==K::AreaMove && p.a<502)m.r[p.a].cell=p.b;
            else if(p.kind==K::AreaCreate && p.a<502) {m.r[p.a].cell=p.b&0xFFFFu;m.r[p.a].kind=p.b>>16&0xFFu;}
            else if(p.kind==K::AreaKind && p.a<502)m.r[p.a].kind=p.b&0xFFu;
            else if(p.kind==K::AreaVoid && p.a<502)m.r[p.a]=Region{};
            else if(p.kind==K::PlaceName && p.b<4 && sedit::place_is_base(p.a)) {std::wstring &n=words[sedit::place_id(p.a)];n.resize(8);n[p.b*2]=static_cast<wchar_t>(p.c&0xFFFFu);n[p.b*2+1]=static_cast<wchar_t>(p.c>>16);}
        }
        for(const auto &x:words)m.name[x.first]=u8(x.second.c_str());
        show(title,m,s.edits.ops);
    }
    return 0;
}
#endif
