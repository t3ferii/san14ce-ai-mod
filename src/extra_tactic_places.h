#pragma once
// The places of the original that take a relay of extra_tactics.h, in one list for the package (native_extra_tactics.inl) and the fixture. The tables come from
// tools/extra_tactic_sites.py, which finds and checks them; the eight below have a shape of their own.
#include "extra_tactics.h"
#include "extra_trait_places.h"
namespace extra_tactics {
static const Branch branch_places[]={
#include "extra_tactic_branches.inl"
};
struct NumberPlace {unsigned id,at;unsigned char len;const char *before;unsigned char obj,world,base;};
static const NumberPlace number_places[]={
#include "extra_tactic_numbers.inl"
};
static const Limit limit_places[]={
#include "extra_tactic_limits.inl"
};
static const Loop loop_places[]={
#include "extra_tactic_loops.inl"
};
struct CallPlace {unsigned id,at,target;};
static const CallPlace call_places[]={            // CALL 22FB30(tactic) or 22BD60(officer, slot): the package hooks these, they are no relays
#include "extra_tactic_calls.inl"
};
enum Own : unsigned {SlotTest,SlotAnswer,LearnLimit,LearnStore,ArmyLimit,ArmyStore,ArmyList,ArmyWindow,OwnCount};
struct OwnPlace {unsigned id,at;unsigned char len;const char *before;};
static const OwnPlace own_places[OwnCount]={
    {GA_22BD60,0x43,9,"\x45\x0F\xB6\x84\x0E\x30\x01\x00\x00"},{GA_22BD60,0x150,9,"\x41\x0F\xB6\x84\x2E\x30\x01\x00\x00"},
    {GA_1F18E0,0x2BD,5,"\x3B\xC5\x0F\x4F\xC5"},{GA_1F18E0,0x2C2,7,"\x88\x84\x0E\x30\x01\x00\x00"},
    {GA_2D4C80,0x2E2,5,"\x3B\xC3\x0F\x4F\xC3"},{GA_2D4C80,0x2E7,5,"\x41\x88\x44\x37\x1D"},
    {GA_232DC0,0x30,6,"\x41\x0F\xB6\x44\x3E\x1D"},{GA_8FD800,0x56,5,"\x0F\xB6\x5C\x01\x1D"}};
using extra_traits::many;using extra_traits::Place;
constexpr unsigned kPlaces=many(branch_places)+many(number_places)+many(limit_places)+many(loop_places)+OwnCount;
// As extra_traits::make_places.
template<class Each> bool make_places(Emit &e,uint64_t image,uint64_t data,Each each) {
    const auto u8=[](const char *s) {return reinterpret_cast<const uint8_t *>(s);};
    const uint64_t world=image+GA(GA_2780F60);bool known=GA(GA_2780F60)!=0;
    const auto rva=[&](unsigned id,unsigned at) {const unsigned f=GA(id);if(!f)known=false;return f+at;};
    constexpr extra_traits::Range range{First,Last,ObjectSize,true};
    for(const Branch &b:branch_places) {const unsigned r=rva(b.id,b.at);each(Place{r,b.len,u8(b.before),nullptr,extra_traits::emit_branch(e,b,image+r,data,world,range)});}
    for(const NumberPlace &p:number_places) {
        const Number n{p.id,p.at,p.len,p.before,p.obj,p.world};const unsigned r=rva(n.id,n.at);
        each(Place{r,n.len,u8(n.before),nullptr,p.base?emit_base(e,n,image+r,data):extra_traits::emit_number(e,n,image+r,data)});
    }
    for(const Limit &l:limit_places)each(Place{rva(l.id,l.at),l.len,u8(l.before),u8(l.after),0});
    for(const Loop &l:loop_places) {const unsigned r=rva(l.id,l.at);each(Place{r,l.len,u8(l.before),nullptr,emit_loop(e,l,image+GA(l.id)+l.start,image+r+l.len,data)});}
    for(unsigned i=0;i<OwnCount;++i) {
        const OwnPlace &o=own_places[i];const unsigned r=rva(o.id,o.at);const uint64_t next=image+r+o.len;
        const uint64_t relay=i==SlotTest?emit_slot(e,o.before,o.len,Rcx,X8,next,data):i==SlotAnswer?emit_slot(e,o.before,o.len,Rbp,Rax,next,data):
            i==LearnLimit || i==ArmyLimit?emit_keep(e,o.before,o.len,next):i==LearnStore?emit_learn(e,o.before,o.len,next,data):
            i==ArmyStore?emit_army_store(e,o.before,o.len,next,data,world):i==ArmyList?emit_army_ask(e,o.before,o.len,X14,Rdi,Rax,next,data,world):emit_army_ask(e,o.before,o.len,Rax,Rcx,Rbx,next,data,world);
        each(Place{r,o.len,u8(o.before),nullptr,relay});
    }
    return known && e.ok;
}
}
