#pragma once
// map1224-42 (user 2026-12-24 「사람들이 기존에는 어떻게 시나리오 공유했냐면 에디터로 원작 파일을 막 수정해서 이런식으로 공유했어」): a scenario
// that was made by writing into the game's own scenario file is kept as the bytes of its body that differ from the original, on one line of the
// .s14scn: `body <check of the original body> <check of this body> <at>:<hex>,<at>:<hex>...`. The copy the game reads is made from the original
// of this PC and those bytes, so every value is the one the maker wrote. Pure functions, no game call; included by scenario_editor_model.h.
// The body is one LWC block after the plain header (San14Library origlib/lwc.py; 9363F0, 935630): "LWC\x1a", u32 size, u32 packed size,
// 256 bytes = the byte of each symbol, bits (first bit first). A number v = n-1 ones, a zero, then n bits of v - (2^n - 2). Below 256 it is a
// symbol, from 256 on a copy from v - 256 bytes back, its length - 3 the next number. The file has to end with the last byte (9363F0).
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <array>
#include <string>
#include <vector>
namespace scenario_body {
constexpr size_t BlockHead=0x10C,BodyMost=4u<<20;
inline uint32_t u32(const std::string &s,size_t at) {uint32_t v;memcpy(&v,s.data()+at,4);return v;}
inline uint64_t check(const std::string &b) {uint64_t h=14695981039346656037ull;for(char c:b)h=(h^static_cast<uint8_t>(c))*1099511628211ull;return h;}
inline bool unpack(const std::string &file,size_t &head,std::string &body) {
    head=file.find(std::string("LWC\x1a",4));if(head==std::string::npos || file.size()-head<BlockHead)return false;
    const uint32_t size=u32(file,head+4),packed=u32(file,head+8);const size_t from=head+BlockHead;
    if(!size || size>BodyMost || packed>file.size()-from)return false;
    const char *symbol=file.data()+head+12;size_t bit=0;const size_t bits=static_cast<size_t>(packed)*8;bool good=true;
    const auto next=[&]()->unsigned {if(bit>=bits) {good=false;return 0;}const unsigned v=static_cast<uint8_t>(file[from+(bit>>3)])>>(7-(bit&7))&1u;++bit;return v;};
    const auto number=[&]()->uint64_t {unsigned n=1;while(next()) {if(++n>24) {good=false;break;}}uint64_t v=0;for(unsigned i=0;i<n;++i)v=v*2+next();return v+(1ull<<n)-2;};
    body.clear();body.reserve(size);
    while(good && body.size()<size) {
        const uint64_t v=number();if(!good)break;
        if(v<256) {body+=symbol[v];continue;}
        const uint64_t back=v-256,count=number()+3;if(!back || back>body.size() || count>size-body.size())return false;
        const size_t at=body.size()-static_cast<size_t>(back);for(uint64_t i=0;i<count;++i)body+=body[at+static_cast<size_t>(i)];
    }
    return good && body.size()==size;
}
// Symbols only (no copies): about half the size of the body, read once per start of a game.
inline std::string pack(const std::string &header,const std::string &body) {
    std::array<uint32_t,256> times{};for(char c:body)++times[static_cast<uint8_t>(c)];
    std::array<unsigned,256> order,rank;for(unsigned i=0;i<256;++i)order[i]=i;
    std::stable_sort(order.begin(),order.end(),[&](unsigned a,unsigned b){return times[a]>times[b];});for(unsigned i=0;i<256;++i)rank[order[i]]=i;
    std::string bits;bits.reserve(body.size());unsigned now=0,have=0;
    const auto put=[&](unsigned v) {now=now*2+(v&1u);if(++have==8) {bits+=static_cast<char>(now);now=have=0;}};
    for(char c:body) {
        const unsigned v=rank[static_cast<uint8_t>(c)];unsigned n=1;while(v>=(2u<<n)-2)++n;
        for(unsigned i=1;i<n;++i)put(1);
        put(0);const unsigned x=v-((1u<<n)-2);for(unsigned i=n;i--;)put(x>>i);
    }
    while(have)put(0);
    std::string out=header+std::string("LWC\x1a",4);const uint32_t size=static_cast<uint32_t>(body.size()),packed=static_cast<uint32_t>(bits.size());
    out.append(reinterpret_cast<const char *>(&size),4);out.append(reinterpret_cast<const char *>(&packed),4);for(unsigned s:order)out+=static_cast<char>(s);
    return out+bits;
}
inline std::string hex(uint64_t v,unsigned digits) {std::string s;for(unsigned i=digits;i--;)s+="0123456789abcdef"[v>>(i*4)&15u];return s;}
inline std::string make_line(const std::string &original,const std::string &mine) {   // "" = the same, or not two bodies of one kind
    if(original.size()!=mine.size() || original==mine)return {};
    std::string out=hex(check(original),16)+" "+hex(check(mine),16)+" ";bool first=true;
    for(size_t i=0;i<mine.size();) {
        if(original[i]==mine[i]) {++i;continue;}
        size_t end=i+1;for(size_t k=end;k<mine.size() && k<end+6;++k)if(original[k]!=mine[k])end=k+1;
        if(!first)out+=',';
        first=false;char at[12];snprintf(at,sizeof(at),"%x",static_cast<unsigned>(i));out+=at;out+=':';for(;i<end;++i)out+=hex(static_cast<uint8_t>(mine[i]),2);
    }
    return out;
}
inline int digit(char c) {return c>='0' && c<='9'?c-'0':c>='a' && c<='f'?c-'a'+10:-1;}
inline bool checks(const std::string &line,uint64_t &from,uint64_t &to) {
    if(line.size()<35 || line[16]!=' ' || line[33]!=' ')return false;
    from=to=0;for(unsigned i=0;i<33;++i) {if(i==16)continue;const int d=digit(line[i]);if(d<0)return false;uint64_t &v=i<16?from:to;v=v<<4|static_cast<unsigned>(d);}
    return true;
}
enum Result:unsigned {Good=0,BadLine,OtherOriginal,BadResult};
// The body of the scenario from the original of this PC; a PC whose original already is this body (the old way: copied over it) is right as it is.
inline Result apply_line(std::string &body,const std::string &line) {
    uint64_t from=0,to=0;if(!checks(line,from,to))return BadLine;
    const uint64_t now=check(body);if(now==to)return Good;
    if(now!=from)return OtherOriginal;
    std::string out=body;
    for(size_t p=34;p<line.size();) {
        size_t at=0;unsigned n=0;while(p<line.size() && digit(line[p])>=0 && n<7) {at=at*16+static_cast<unsigned>(digit(line[p]));++p;++n;}
        if(!n || p>=line.size() || line[p]!=':')return BadLine;
        ++p;
        while(p<line.size() && line[p]!=',') {
            if(p+1>=line.size() || digit(line[p])<0 || digit(line[p+1])<0 || at>=out.size())return BadLine;
            out[at++]=static_cast<char>(digit(line[p])*16+digit(line[p+1]));p+=2;
        }
        if(p<line.size())++p;
    }
    if(check(out)!=to)return BadResult;
    body=std::move(out);return Good;
}
}
