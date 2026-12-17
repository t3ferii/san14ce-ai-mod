#pragma once
// AI_TacticsMod\load_list.ini (refactor stage 2, 2026-12-14; docs/MOD_MANAGER_DESIGN.md I-M1/I-M4). The installer writes it; the loader
// reads it once at game start and loads the packages it names, in file order, before Convenience starts (src/package_api.h).
//   [packages]
//   SAN14F_caravan_stay.dll=1      ; 1 = load, 0 = installed but off (the mod manager's switch; takes effect at the next start)
// A missing file or section = no packages = the loader behaves exactly as before. Nothing here touches Windows, so
// tests/load_list_fixture.cpp runs the same code on any compiler; module_loader.cpp supplies the Windows side (Ops).
// Rules (each refused line is logged, never guessed at):
//  - name: SAN14F_ + 1..20 of [A-Za-z0-9_] + .dll, compared without case (so it is at most 31 characters and can be a Host owner);
//    no folder part, so a package always comes from the loader's own folder.
//  - value: exactly 1 or 0 (spaces around it ignored). Anything else is refused.
//  - a name already listed (any case) is refused; the first line wins.
//  - at most kMax lines are read; later ones are refused as too_many.
#include <stdint.h>
#include <stddef.h>
#include "package_api.h"
namespace load_list {
constexpr int kMax=32;
constexpr int kNameMax=31;
// status per line; also the second value of the package_load log line
enum Status : int {
    Started=1,          // loaded, described, start() returned true
    Off=2,              // value 0: not loaded
    BadName=-1,         // not SAN14F_<id>.dll, too long, or a folder part
    BadValue=-2,        // value not 1 or 0
    Duplicate=-3,       // same name (any case) listed before
    TooMany=-4,         // past kMax lines
    LoadFailed=-5,      // file missing or LoadLibrary failed
    NoDescribe=-6,      // no SAN14FeatureDescribe export, or it returned nullptr
    BadDesc=-7,         // size too small, abi or id wrong
    StartFailed=-8,     // start() returned false
    Skipped=-9          // the loader did not start packages (no Convenience start); logged so a missing package is never silent
};
struct Entry {
    char name[kNameMax+1];   // ASCII copy of the file name as written (case kept)
    int status;              // Off, a refusal, or 0 = to be loaded (set to Started or a load error by start_all)
};
inline char lower(char c) {return c>='A' && c<='Z'?static_cast<char>(c-'A'+'a'):c;}
inline bool same_name(const char *a,const char *b) {
    for(;*a && *b;++a,++b)if(lower(*a)!=lower(*b))return false;
    return *a==*b;
}
inline bool id_char(wchar_t c) {return (c>=L'a' && c<=L'z') || (c>=L'A' && c<=L'Z') || (c>=L'0' && c<=L'9') || c==L'_';}
inline bool prefix_i(const wchar_t *s,const wchar_t *p,size_t n) {
    for(size_t i=0;i<n;++i) {
        wchar_t a=s[i],b=p[i];
        if(a>=L'A' && a<=L'Z')a=static_cast<wchar_t>(a-L'A'+L'a');
        if(b>=L'A' && b<=L'Z')b=static_cast<wchar_t>(b-L'A'+L'a');
        if(a!=b)return false;
    }
    return true;
}
inline bool space(wchar_t c) {return c==L' ' || c==L'\t';}
// One "name=value" line of the section (as GetPrivateProfileSectionW returns it: comments and blank lines already dropped).
// Fills e and returns its status (0 = to load).
inline int parse_line(const wchar_t *line,size_t length,Entry &e) {
    e.name[0]=0;
    size_t eq=0;while(eq<length && line[eq]!=L'=')++eq;
    size_t a=0,b=eq;while(a<b && space(line[a]))++a;while(b>a && space(line[b-1]))--b;
    const size_t n=b-a;
    const wchar_t *name=line+a;
    // copy what fits (ASCII only) so even a refused line can be named in the log
    size_t k=0;
    for(;k<n && k<static_cast<size_t>(kNameMax);++k)e.name[k]=name[k]>0x20 && name[k]<0x7F?static_cast<char>(name[k]):'?';
    e.name[k]=0;
    bool ok=n>=12 && n<=static_cast<size_t>(kNameMax) && prefix_i(name,L"SAN14F_",7) && prefix_i(name+n-4,L".dll",4);
    for(size_t i=7;ok && i<n-4;++i)ok=id_char(name[i]);
    if(!ok)return BadName;
    if(eq>=length)return BadValue;
    size_t v=eq+1,w=length;while(v<w && space(line[v]))++v;while(w>v && space(line[w-1]))--w;
    if(w-v!=1 || (line[v]!=L'1' && line[v]!=L'0'))return BadValue;
    return line[v]==L'1'?0:Off;
}
// section: the double-NUL-terminated buffer of GetPrivateProfileSectionW (nullptr or empty = no packages). Returns the number of
// entries written to out (every line up to kMax, refused ones included, so the log names them); *too_many counts the lines after kMax.
inline int parse(const wchar_t *section,Entry *out,int *too_many) {
    int count=0;if(too_many)*too_many=0;
    for(const wchar_t *p=section;p && *p;) {
        size_t length=0;while(p[length])++length;
        if(count>=kMax) {if(too_many)++*too_many;}
        else {
            Entry &e=out[count];
            e.status=parse_line(p,length,e);
            if(e.status==0 || e.status==Off)
                for(int i=0;i<count;++i)if((out[i].status==0 || out[i].status==Off) && same_name(out[i].name,e.name)) {e.status=Duplicate;break;}
            ++count;
        }
        p+=length+1;
    }
    return count;
}
// Ops: void *load(const char *name)             - the package file beside the loader, or nullptr
//      DescribeFeature describe(void *module)    - its SAN14FeatureDescribe, or nullptr
//      void log(const char *name,int position,int status)   - one package_load line (position = 1-based line number)
// host_: Host's API or nullptr, passed to start(). run_=false (Convenience will not start) marks every to-load line Skipped.
// Names end in _ so no includer's global (C4459 under /W4 /WX) is hidden when the template is instantiated.
// Loads and starts in list order; a failing package never stops the next one. Returns how many started.
template<class Ops> int start_all(Entry *entries_,int count_,int too_many_,const San14HostApiV1 *host_,bool run_,Ops &ops_) {
    int started_=0;
    for(int i_=0;i_<count_;++i_) {
        Entry &e_=entries_[i_];
        if(e_.status==0) {
            if(!run_)e_.status=Skipped;
            else if(void *module_=ops_.load(e_.name)) {
                const DescribeFeature describe_=ops_.describe(module_);
                const San14FeatureDescV1 *d_=describe_?describe_(san14_package_abi):nullptr;
                if(!d_)e_.status=NoDescribe;
                else if(d_->size<offsetof(San14FeatureDescV1,start)+sizeof(d_->start) || d_->abi!=san14_package_abi || !d_->start || !d_->id)e_.status=BadDesc;
                else {
                    size_t n_=0;bool id_ok_=true;
                    for(;d_->id[n_] && n_<=static_cast<size_t>(kNameMax);++n_)if(d_->id[n_]<0x20 || d_->id[n_]>0x7E)id_ok_=false;
                    if(!id_ok_ || n_<1 || n_>static_cast<size_t>(kNameMax))e_.status=BadDesc;
                    else e_.status=d_->start(host_)?Started:StartFailed;
                }
            }
            else e_.status=LoadFailed;
        }
        if(e_.status==Started)++started_;
        ops_.log(e_.name,i_+1,e_.status);
    }
    if(too_many_)ops_.log("load_list",too_many_,TooMany);   // position = how many lines were dropped
    return started_;
}
}
