// tools/scenario_packs.py runs this: a changed scenario file of the game (scedaexceNN.s14) -> a scenario of ours, with a short title (map1224-57·58).
// Lines of the job file (UTF-8, tab): original file, changed file, base number, title, introduction, out file. The conversion is the DLL's (src/scenario_import.h).
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <cstddef>
#include <cstdio>
#include <fstream>
#include <iterator>
#include "../src/scenario_editor_model.h"
#include "../src/scenario_import.h"
static std::wstring wide(const std::string &s) {const int n=MultiByteToWideChar(CP_UTF8,0,s.data(),static_cast<int>(s.size()),nullptr,0);std::wstring w(static_cast<size_t>(n),L'\0');if(n)MultiByteToWideChar(CP_UTF8,0,s.data(),static_cast<int>(s.size()),&w[0],n);return w;}
static bool load(const std::string &path,std::string &out) {std::ifstream f(wide(path).c_str(),std::ios::binary);if(!f)return false;out.assign(std::istreambuf_iterator<char>(f),{});return true;}
int wmain(int n,wchar_t **a) {
    if(n!=2)return 2;
    std::ifstream jobs(a[1],std::ios::binary);std::string line;unsigned bad=0,done=0;
    while(std::getline(jobs,line)) {
        while(!line.empty() && line.back()=='\r')line.pop_back();
        if(line.empty())continue;
        std::vector<std::string> c;size_t at=0;for(;;) {const size_t t=line.find('\t',at);c.push_back(line.substr(at,t==std::string::npos?t:t-at));if(t==std::string::npos)break;at=t+1;}
        if(c.size()!=6) {printf("bad line\n");++bad;continue;}
        scenario_import::Files f;f.folder=wide(c[3]);
        if(!load(c[0],f.scene_here) || !load(c[1],f.scene)) {printf("cannot read: %s\n",c[1].c_str());++bad;continue;}
        scenario_import::Result r=scenario_import::import(f,[](uint32_t) {return 0u;});
        if(!r.error.empty() || r.s.base!=atoi(c[2].c_str())) {printf("refused: %s\n",c[1].c_str());++bad;continue;}
        r.s.name=wide(c[3]);r.s.intro=wide(c[4]);r.s.edits.name=r.s.name;
        const std::string text=sedit::serialize_scenario(r.s);sedit::Scenario back;unsigned skipped=9;std::string head,body,want;size_t x=0,y=0;
        const bool same=sedit::parse_scenario(text,back,&skipped) && !skipped && back.body==r.s.body && scenario_body::unpack(f.scene_here,x,body) && scenario_body::unpack(f.scene,y,want) && scenario_body::apply_line(body,back.body)==scenario_body::Good && body==want;
        if(!same) {printf("not the same when read again: %s\n",c[1].c_str());++bad;continue;}
        std::ofstream out(wide(c[5]).c_str(),std::ios::binary);out<<text;if(!out) {++bad;continue;}
        if(getenv("PACK_BODIES")) {std::ofstream b(wide(std::string(getenv("PACK_BODIES"))+"/"+std::to_string(done)+".body").c_str(),std::ios::binary);b<<want;}   // for the native engine
        ++done;
        printf("ok\t%s\t%zu\tleft %zu\n",c[3].c_str(),text.size(),r.left.size());
    }
    return bad?1:0;
}
