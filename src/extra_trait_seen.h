// The places where the package of the new traits stands (extra_trait_branches.inl) as the fingerprints of other features see them. A feature that goes in later than the package
// (the mod window turns it on, or it waited for another mod) would find our relay inside the range it knows the original by, and stay off until the next start (review1228).
// For it such a place counts as the original's when the jump leaves the game and the rest is filled; every other byte still has to be the original's.
#pragma once
#include <cstdint>
#include "game_addresses.h"
namespace extra_trait_seen {
struct Place {unsigned id,at;unsigned char len;const char *before;unsigned char number,to,world,anew;};
static const Place places[]={
#include "extra_trait_branches.inl"
};
inline bool same(const unsigned char *img,unsigned rva,unsigned n,unsigned long long expected) {   // after the plain fingerprint of [rva, rva + n) differed
    if(!rva)return false;
    const Place *in[8];unsigned many=0;const unsigned size=ga::image_size_of(img);
    for(const Place &p:places)if(const unsigned at=GA(p.id)?GA(p.id)+p.at:0u;at && at<rva+n && rva<at+p.len && many<8 && ga::observer_shape(img,size,at,p.len))in[many++]=&p;
    if(!many)return false;
    unsigned long long h=0xcbf29ce484222325ull;
    for(unsigned i=0;i<n;++i) {
        unsigned char c=img[rva+i];
        for(unsigned k=0;k<many;++k)if(const unsigned at=GA(in[k]->id)+in[k]->at;rva+i>=at && rva+i<at+in[k]->len)c=static_cast<unsigned char>(in[k]->before[rva+i-at]);
        h=(h^c)*0x100000001b3ull;
    }
    return h==expected;
}
}
