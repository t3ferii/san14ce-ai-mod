#pragma once
// The places of the original that take a relay of extra_traits.h, in one list for the package (native_extra_traits.inl), the fixture and the
// bench. The three tables come from tools/extra_trait_sites.py, the seven below have a shape of their own.
#include "extra_traits.h"
#include "game_addresses.h"
namespace extra_traits {
static const Branch branch_places[]={
#include "extra_trait_branches.inl"
};
static const Number number_places[]={
#include "extra_trait_numbers.inl"
};
static const Limit limit_places[]={
#include "extra_trait_limits.inl"
};
struct OwnPlace {unsigned id,at;unsigned char len;const char *before;unsigned out;};     // out = where its branch goes, from the function's start
static const OwnPlace own_places[OwnCount]={
    {GA_232030,0x7F,8,"\x0F\xB7\x84\x5F\x18\x01\x00\x00",0},{GA_2346A0,0xA6,9,"\x74\x2A\x48\xFF\xC3\x48\x83\xC7\x02",0xD2},
    {GA_22DDF0,0x67,5,"\x83\xFA\x63\x77\x0B",0x77},{GA_235C10,0x39,5,"\x83\xF8\x63\x77\x09",0x47},
    {GA_2ECFAC,0x3FB,5,"\x83\xF9\x63\x76\x25",0x425},{GA_2F4B1D,0x36C,5,"\x83\xF9\x63\x76\x25",0x396},
    {GA_2B4CA0,0x25D,7,"\x3D\x63\x01\x00\x00\x7F\x05",0x269}};
template<class T,size_t N> constexpr unsigned many(const T (&)[N]) {return static_cast<unsigned>(N);}
constexpr unsigned kPlaces=many(branch_places)+many(number_places)+many(limit_places)+OwnCount;
struct Place {unsigned rva;unsigned char len;const uint8_t *before,*after;uint64_t relay;};   // after: the bytes themselves change (relay 0)
// Every relay into e, every place to each(Place). image = where the game stands, data = where Data stands. false = an address is unknown or out of reach.
template<class Each> bool make_places(Emit &e,uint64_t image,uint64_t data,Each each) {
    const auto u8=[](const char *s) {return reinterpret_cast<const uint8_t *>(s);};
    const uint64_t world=image+GA(GA_2780F60);bool known=GA(GA_2780F60)!=0;
    const auto rva=[&](unsigned id,unsigned at) {const unsigned f=GA(id);if(!f)known=false;return f+at;};
    for(const Branch &b:branch_places) {const unsigned r=rva(b.id,b.at);each(Place{r,b.len,u8(b.before),nullptr,emit_branch(e,b,image+r,data,world)});}
    for(const Number &n:number_places) {const unsigned r=rva(n.id,n.at);each(Place{r,n.len,u8(n.before),nullptr,emit_number(e,n,image+r,data)});}
    for(const Limit &l:limit_places)each(Place{rva(l.id,l.at),l.len,u8(l.before),u8(l.after),0});
    for(unsigned i=0;i<OwnCount;++i) {
        const OwnPlace &o=own_places[i];const unsigned r=rva(o.id,o.at);const uint64_t next=image+r+o.len,out=image+GA(o.id)+o.out;
        const uint64_t relay=i==AskSlot?emit_ask(e,next,data):i==HasTrait?emit_has(e,out,next,data):i==Radius?emit_new_range(e,2,out,next):
            i==Alive?emit_alive(e,out,next,data):i==Troops?emit_troops(e,out,next,data):emit_kind(e,out,next,data);
        each(Place{r,o.len,u8(o.before),nullptr,relay});
    }
    return known && e.ok;
}
}
