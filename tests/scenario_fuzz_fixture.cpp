// map1224-80 (user 2026-12-24 「recon 으로 여러 극한상황 테스트도 해보고」): a shared scenario comes from somebody else, so any bytes may be in it. Broken files go
// through every reader, and random ops of every kind go through the way a new game takes them, on a fake world, built with the address checker
// (tests/scenario_fuzz_build.ps1). A fault stops the run with the place; the seed is printed. Not an in-game check.
// scenario_fuzz <kind: text ops art> <seed from> <seconds> [files...]
#define _CRT_SECURE_NO_WARNINGS
#define main fixture_main
#include "scenario_editor_fixture.cpp"
#undef main
#include "../src/scenario_share.h"
#include <chrono>
#include <sstream>
namespace fuzz {
static unsigned long long state;
static unsigned next() {state^=state<<13;state^=state>>7;state^=state<<17;return static_cast<unsigned>(state>>16);}
static unsigned pick(unsigned n) {return n?next()%n:0u;}
static std::string load(const char *p) {std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>());}
static const char *const numbers[]={"0","1","46","50","51","52","61","62","126","127","255","256","343","344","500","501","1000","1850","1851","3000","3001","4000","4001","5003","6000","6001","7000","7999","8000","9999","48399","48400","65535","65536","2147483647","2147483648","4294967295","-1","99999999999999999999","x",""};
static std::string number() {return pick(3)?numbers[pick(static_cast<unsigned>(std::size(numbers)))]:std::to_string(pick(70000));}
// A line of any op kind, any numbers.
static std::string any_line() {
    const OpKind k=static_cast<OpKind>(1+pick(OpKindLast));std::string s=op_word(k);const unsigned n=pick(8)?3u:pick(6);
    for(unsigned i=0;i<n;++i)s+=" "+number();
    if(k==OpKind::Text || !pick(30)) {s+=" ";const unsigned len=pick(4)?pick(20):pick(3000);for(unsigned i=0;i<len;++i)s+=static_cast<char>(pick(5)?0x20+pick(0x5F):1+pick(255));}
    return s;
}
static void change(std::string &t) {
    if(t.empty())return;
    const unsigned at=pick(static_cast<unsigned>(t.size()));
    switch(pick(9)) {
    case 0:t[at]=static_cast<char>(pick(256));break;
    case 1:t.resize(at);break;
    case 2:t.erase(at,1+pick(64));break;
    case 3:t.insert(at,t.substr(pick(static_cast<unsigned>(t.size())),1+pick(200)));break;
    case 4:t.insert(at,number());break;
    case 5:{const size_t e=t.find('\n',at);t.insert(e==std::string::npos?t.size():e+1,any_line()+"\n");break;}
    case 6:{size_t b=at;while(b<t.size() && (t[b]<'0' || t[b]>'9'))++b;size_t e=b;while(e<t.size() && t[e]>='0' && t[e]<='9')++e;t.replace(b,e-b,number());break;}
    case 7:t.insert(at,1+pick(3000),static_cast<char>(pick(2)?'9':pick(256)));break;
    default:t[at]^=static_cast<char>(1u<<pick(8));
    }
}
static size_t used;
static void readers(const std::string &t) {
    Scenario s;unsigned bad=0;
    if(parse_scenario(t,s,&bad)) {
        for(const std::string &l:s.roster) {SeatForce f;if(read_roster_line(l,f))used+=f.people.size();}
        std::vector<uint8_t> cells;if(!s.around.empty())used+=decode_around(s.around,cells);
        // what is read once is written and read again as the same list
        // (a line may stand twice after an op that seals the ones before it was itself put away: the first reading drops it, the next ones change nothing)
        EditSet back,again;unsigned skipped=0,more=0;const bool good=parse(serialize(s.edits),back,&skipped);const std::string once=serialize(back);
        if(!good || skipped || back.ops.size()>s.edits.ops.size() || !parse(once,again,&more) || more || serialize(again)!=once) {++failures;printf("FAIL round trip: %zu ops, %zu, %zu back, %u skipped\n",s.edits.ops.size(),back.ops.size(),again.ops.size(),skipped);if(once.size()<4000)printf("%s-- again\n%s--\n",once.c_str(),serialize(again).c_str());}
    }
    EditSet e;used+=parse(t,e,&bad);used+=parse_numbers(t).size()+parse_pack(t,false).size()+parse_pack(t,true).size();std::vector<Expect> x;used+=parse_expect(t,x);
    uint64_t from=0,to=0;std::string plain(4000,'a');if(scenario_body::checks(t.substr(0,t.find('\n')),from,to))used+=scenario_body::apply_line(plain,t.substr(0,t.find('\n')));
}
static bool art(std::string t) {   // a head of pictures, or the body of a scenario file
    for(unsigned k=1+pick(5);k--;)change(t);
    std::vector<ArtPart> parts;used+=art_read(t,pick(2)?t.size():pick(1u<<30),parts);for(const auto &p:parts)used+=p.size;
    size_t head=0;std::string body;if(scenario_body::unpack(t,head,body)) {seat_body::Place at;used+=seat_body::places(body,at);}
    return true;
}
// The way of a new game (scenario_editor_dll.cpp, San14Headless edit_bridge.cpp): fit, structure, map, people out of the gates, links, audit.
static void game(std::vector<Op> ops) {
    LateHold hold;Fake f;World w;late_world(f,w);late_state().reset();
    EditSet s;for(const Op &o:ops)s.put(o);
    std::vector<Drop> drops;s.ops=fit_ops(w,s.ops,{},drops);
    const Split split=split_of(w,s);std::vector<Op> no;apply_structure(w,s,split,&no);
    apply_map(w,s,false);if(people_to_gates(w,s.ops))settle_world(w);
    std::vector<Adjacency> adj;std::vector<uint8_t> changed;unsigned dropped=0;
    if(compute_links(w,s,adj,changed,&dropped))for(unsigned k=1;k<=MaxArea;++k)if(changed[k] && area_at(w,k))write_adjacency(w,k,adj[k]);
    if(links_bases(s.ops))used+=compute_base_links(w,s.ops).size();
    settle_world(w);
#ifndef NO_RUNTIME_LOG
    audit::Result r;audit::run(w,r,4000);
#endif
    used+=no.size()+drops.size();
}
static unsigned value() {
    static const unsigned edge[]={0,1,2,5,9,10,20,46,47,50,51,52,61,62,100,122,126,127,128,254,255,256,343,344,499,500,501,600,1850,2001,3001,4000,5003,6000,7000,48399,48400,60000,65535,0x7FFFFFFF,0xFFFFFFFF};
    const unsigned d=pick(10);return d<5?pick(12):d<7?pick(130):d<9?edge[pick(static_cast<unsigned>(std::size(edge)))]:next();
}
}
int main(int argc,char **argv) {
    setvbuf(stdout,nullptr,_IONBF,0);if(argc<4)return 2;
    const std::string kind=argv[1];const unsigned first=static_cast<unsigned>(atoi(argv[2]));const double most=atof(argv[3]);
    std::vector<std::string> files;for(int i=4;i<argc;++i)files.push_back(fuzz::load(argv[i]));
    if(files.empty())files.push_back("san14-scenario 2\nname x\nintro y\nbase 3\nterrain 500 5 0\nbaseowner 2 1 0\n");
    const auto start=std::chrono::steady_clock::now();unsigned runs=0,seed=first,ops_in=0;
    FILE *last=fopen((std::string("fuzz_")+kind+"_last.txt").c_str(),"w");
    for(;std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<most && failures<5;++seed,++runs) {
        fuzz::state=seed*0x9E3779B97F4A7C15ull|1;if(last) {fseek(last,0,SEEK_SET);fprintf(last,"%u        \n",seed);fflush(last);}
        const int before=failures;
        if(kind=="ops") {
            std::vector<Op> ops;const unsigned n=1+fuzz::pick(60);
            while(ops.size()<n) {const Op o{static_cast<OpKind>(1+fuzz::pick(OpKindLast)),fuzz::value(),fuzz::value(),fuzz::value()};if(o.kind!=OpKind::Text && op_valid(o))ops.push_back(o);}
            ops_in+=n;fuzz::game(std::move(ops));
        } else if(kind=="art")fuzz::art(files[fuzz::pick(static_cast<unsigned>(files.size()))]);
        else {
            std::string t=files[fuzz::pick(static_cast<unsigned>(files.size()))];for(unsigned k=1+fuzz::pick(12);k--;)fuzz::change(t);
            fuzz::readers(t);
        }
        if(failures!=before)printf("seed %u\n",seed);
    }
    if(last)fclose(last);
    printf("{\"fuzz\":\"%s\",\"seeds\":\"%u..%u\",\"runs\":%u,\"ops\":%u,\"used\":%zu,\"failures\":%d}\n",kind.c_str(),first,seed-1,runs,ops_in,fuzz::used,failures);
    return failures?1:0;
}
