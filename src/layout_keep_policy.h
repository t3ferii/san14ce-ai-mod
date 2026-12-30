#pragma once
// U35, user 2026-11-10: retain after the first slow synchronous load.
// Caller serializes reservations; no game calls or resource ownership here.
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>
namespace layout_keep_core {
constexpr size_t kMax=512;
inline bool wanted(bool keep_on,int async,const char *name,double ms) {
    return keep_on && !async && name && *name && ms>=5.0;
}
inline bool reserve(std::vector<std::string> &names,const std::string &name) {
    if(name.empty() || names.size()>=kMax || std::find(names.begin(),names.end(),name)!=names.end())return false;
    names.push_back(name);return true;
}
inline void cancel(std::vector<std::string> &names,const std::string &name) {
    auto it=std::find(names.begin(),names.end(),name);
    if(it!=names.end())names.erase(it);
}
// uiview1225: the 'callers' column of layout_wait.csv, innermost first ("4E966E>4EAA9C>506EDD"). Whole entries only: a full buffer drops
// the rest instead of cutting a number in half.
constexpr unsigned kChain=16;
inline unsigned chain_text(const unsigned *rvas,unsigned count,char *out,size_t size) {
    size_t used=0;unsigned written=0;if(size)*out=0;
    for(unsigned i=0;i<count;++i) {
        char one[12];const int n=std::snprintf(one,sizeof(one),written?">%X":"%X",rvas[i]);
        if(n<=0 || used+static_cast<size_t>(n)+1>size)break;
        for(int k=0;k<=n;++k)out[used+static_cast<size_t>(k)]=one[k];
        used+=static_cast<size_t>(n);++written;
    }
    return written;
}
}
