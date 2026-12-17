// game_view equivalence fixture (docs/GAME_VIEW.md): every generated accessor must read exactly what the raw read it
// replaces reads. The raw reads below are copies of native_core.inl (word/dword/pointer/table, byte p[off]); the objects
// are filled with seeded random bytes, so a wrong offset, width or sign shows as a mismatch on some seed.
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <type_traits>
#include <vector>
#include "../src/game_view.h"

using Obj = unsigned char *;
static unsigned short word(Obj p,unsigned off) {return *reinterpret_cast<unsigned short *>(p+off);}
static unsigned dword(Obj p,unsigned off) {return *reinterpret_cast<unsigned *>(p+off);}
static Obj pointer(Obj p,unsigned off) {return *reinterpret_cast<Obj *>(p+off);}
static Obj table_on(Obj root,unsigned offset,unsigned id,unsigned maximum) {   // native_core table() with the root passed in
    return root && id<=maximum?pointer(root,offset+id*8):nullptr;
}

// Drop-in: the replaced call sites (native_personnel.inl, native_officer_filter.inl) see the same types as the raw reads.
static_assert(std::is_same<decltype(game_view::person::injury_grade(Obj())),std::remove_reference<decltype(Obj()[0x161])>::type>::value,"injury_grade type");
static_assert(std::is_same<decltype(game_view::person::game_id(Obj())),decltype(word(Obj(),0x10))>::value,"game_id type");
static_assert(std::is_same<decltype(game_view::world::person_by_id(Obj(),1)),decltype(table_on(Obj(),0x158,1,6000))>::value,"person_by_id type");

static unsigned checks=0,failures=0;
static void expect(bool ok,const char *what,unsigned a=0,unsigned b=0) {
    ++checks;
    if(!ok){++failures;printf("FAIL %s %u %u\n",what,a,b);}
}
static uint32_t rng=1;
static unsigned char next_byte() {rng=rng*1664525u+1013904223u;return static_cast<unsigned char>(rng>>24);}
static void fill(std::vector<unsigned char> &v) {for(auto &c:v)c=next_byte();}

namespace gp=game_view::person;
namespace gc=game_view::city;
namespace gw=game_view::world;

static void person_case(Obj p) {
    expect(gp::game_id(p)==word(p,0x10),"game_id");
    // scenario_editor_ui.inl reads the surname as wide_name(p+PersonSurname,7): 7 UTF-16 characters ending where the
    // given name starts (+0x20). The library writes this utf16[14] in bytes.
    expect(reinterpret_cast<const unsigned char *>(gp::surname(p))==p+0x12 && gp::surname_len==7
           && gp::surname_off+gp::surname_len*2==0x20,"surname");
    for(unsigned i=0;i<gp::surname_len;++i) {
        uint16_t ch;memcpy(&ch,gp::surname(p)+i,2);
        expect(ch==word(p,0x12+2*i),"surname char",i);
    }
    expect(gp::gender(p)==p[0xA9],"gender");
    expect(gp::birth(p)==word(p,0xAC),"birth");
    expect(gp::death(p)==word(p,0xAE),"death");
    expect(gp::home_base(p)==word(p,0xE2),"home_base");
    expect(gp::location(p)==word(p,0xE4),"location");
    expect(gp::status(p)==p[0xE6],"status");
    expect(gp::post(p)==p[0xE7],"post");
    expect(gp::loyalty(p)==p[0xE8],"loyalty");
    for(unsigned i=0;i<5;++i)expect(gp::ability_base(p,i)==p[0xEC+i],"ability_base",i);
    expect(gp::ability_base(p,5)==0 && gp::ability_base_count==5,"ability_base bound");
    expect(gp::injury_grade(p)==p[0x161],"injury_grade");   // native_personnel.inl: actor[0x161]
    expect(gp::prev_lord(p)==word(p,0x162),"prev_lord");
}

static void city_case(Obj c) {
    expect(gc::governor(c)==word(c,0x2E),"governor");
    expect(gc::gold(c)==dword(c,0x34),"gold");
    expect(gc::food(c)==dword(c,0x38),"food");
    expect(gc::troops(c)==dword(c,0x3C),"troops");
    expect(gc::wounded_pool(c)==dword(c,0x40),"wounded_pool");
    expect(gc::morale(c)==c[0x44],"morale");
    expect(gc::base_no(c)==word(c,0x4E),"base_no");
    expect(gc::size(c)==c[0xB8],"size");
}

int main() {
    std::vector<unsigned char> person(496),city(360);
    for(uint32_t seed=1;seed<=200;++seed) {
        rng=seed;fill(person);fill(city);
        person_case(person.data());city_case(city.data());
    }
    // World lookups: the generated lookup must return the same pointer as table() for every id, in range and out of it.
    std::vector<unsigned char> root(0xDD38+0x40*8);
    rng=7;fill(root);
    for(unsigned id=0;id<=6005;++id)
        expect(gw::person_by_id(root.data(),id)==table_on(root.data(),0x158,id,6000),"person_by_id",id);
    for(unsigned id=0;id<=0x3F;++id)
        expect(gw::city_by_id(root.data(),id)==table_on(root.data(),0xDD38,id,0x33),"city_by_id",id);
    expect(gw::person_by_id(nullptr,1)==nullptr && gw::city_by_id(nullptr,1)==nullptr,"null root");
    // The bounds our code writes by hand: 0x1771 (person, exclusive) and city ids 0..0x33.
    expect(gw::person_by_id_last+1==0x1771 && gw::city_by_id_last==0x33,"bounds");
    printf("{\"fixture\":\"game_view\",\"checks\":%u,\"failures\":%u}\n",checks,failures);
    return failures?1:0;
}
