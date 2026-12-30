#pragma once
// Traits 356..1355 beside the original's 356 (traits1227-5; docs/TRAIT_TACTIC_FORMATION_RESEARCH.md 1.6). No Windows, no game: the tables, what a save
// is given instead of our numbers, and the relays' machine code, so that the fixture and the bench of the original's own code
// (tests/extra_traits_fixture.cpp, tools/extra_trait_bench.py) run what the package installs.
//
// The rule of it: nothing of the original's holds a number of ours, except the 36 slots an army keeps for the traits of its neighbours, and
// those are written to a save as the original's number. An officer's slot holds an original number (the base: the trait ours was made after,
// or 0); our row for the same slot names the base it was made for, and counts only while the slot still holds it.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
namespace extra_traits {
constexpr unsigned First=356,Last=1355,Count=Last-First+1,ObjectSize=0xE8,People=8192,Slots=9,RowCells=16,ArmySlots=36;
struct Cell {uint16_t base,extra;};
struct Row {Cell slot[RowCells];};          // 64 bytes: the relay finds it with a shift
static_assert(sizeof(Row)==64,"the relay's shift");
// One block near the image: what the relays read. Objects and rows stand elsewhere and never move.
struct Data {
    uint64_t vbase,lo,hi;                    // objects - First*ObjectSize, first object, behind the last one
    uint64_t rows;
    uint16_t base_of[Last+1];                // by our number: the original trait it was made after, 0 = none
};
inline bool ours(unsigned n) {return n-First<Count;}
// ---- what an army's slots look like to the original
// To a save: our number -> what the giver's own slot holds for it. An officer has an original's number once (226DB0), so with the giver's number (+ACh) it is found
// again. 0 (a trait without a base, or a second one of a base) reads as a free slot, and of those an officer can have several: then the time the slot has left
// (+F4h, 720 at most), which the original neither reads nor clears in a free slot, says beside the time which of his slots it was. Nothing is ever guessed after a load
// (traits1227-6: the first that fits stays in the army as long as it is in reach, 2FF450 asks only the giver's condition again).
constexpr unsigned LeftBits=10,LeftMask=(1u<<LeftBits)-1;
static_assert(720<=LeftMask && (Slots<<LeftBits|LeftMask)<=0xFFFF,"time and slot in 16 bits");
template<class RowOf> unsigned to_file(const Data &d,const uint16_t *live,const uint16_t *giver,const uint16_t *left,uint16_t out[ArmySlots],uint16_t out_left[ArmySlots],RowOf row_of) {
    unsigned n=0;
    for(unsigned i=0;i<ArmySlots;++i) {
        out[i]=live[i];out_left[i]=left[i];if(!ours(live[i]))continue;
        out[i]=d.base_of[live[i]];++n;                         // from somebody who has it no more: the trait it was made after
        if(const Row *r=giver[i]?row_of(giver[i]):nullptr)for(unsigned k=0;k<Slots;++k)if(r->slot[k].extra==live[i]) {
            out[i]=r->slot[k].base;if(!out[i])out_left[i]=static_cast<uint16_t>((left[i]&LeftMask)|(k+1)<<LeftBits);
            break;
        }
    }
    return n;
}
// After a load: (number, giver, time left) -> what stands live there, by the giver's cell, which counts while his slot still holds its base. What is ours already
// keeps its slot, so a second time changes nothing. row_of(giver) / slots_of(giver) = nullptr for nobody. How many became ours.
template<class RowOf,class SlotsOf> unsigned army_from_file(uint16_t *number,const uint16_t *giver,uint16_t *left,RowOf row_of,SlotsOf slots_of) {
    unsigned n=0;
    for(unsigned i=0;i<ArmySlots;++i) {
        const unsigned g=giver[i],mark=number[i]?0:left[i]>>LeftBits;if(!g || ours(number[i]) || (!number[i] && !mark))continue;
        const Row *r=row_of(g);const uint16_t *s=slots_of(g);if(!r || !s)continue;
        const auto mine=[&](unsigned k) {return r->slot[k].extra && r->slot[k].base==s[k];};
        unsigned k=0;
        if(mark) {left[i]&=LeftMask;k=mark-1;if(k>=Slots || !mine(k))continue;}
        else {while(k<Slots && !(s[k]==number[i] && mine(k)))++k;if(k==Slots)continue;}
        number[i]=r->slot[k].extra;++n;
    }
    return n;
}
inline bool holds(const Row &r,unsigned n) {for(unsigned k=0;k<Slots;++k)if(r.slot[k].extra==n)return true;return false;}
// ---- the relays
struct Branch {unsigned id,at;unsigned char len;const char *before;unsigned char num,dst,world,anew;};
struct Number {unsigned id,at;unsigned char len;const char *before;unsigned char obj,world;};
struct Limit {unsigned id,at;unsigned char len;const char *before,*after;};
struct Emit {
    uint8_t *at;const uint8_t *end;uint64_t run;      // run - at: the address the code runs at minus where it is written
    bool ok=true;
    void put(uint8_t b) {if(at<end)*at++=b;else ok=false;}
    void put(const void *p,size_t n) {const uint8_t *b=static_cast<const uint8_t *>(p);for(size_t i=0;i<n;++i)put(b[i]);}
    template<size_t N> void hex(const uint8_t (&b)[N]) {put(b,N);}
    void u32(uint32_t v) {put(&v,4);}
    uint64_t here() const {return run+reinterpret_cast<uintptr_t>(at);}
    void rel(uint64_t target,unsigned behind=0) {      // rel32 to target; behind = bytes of the instruction after it
        const int64_t d=static_cast<int64_t>(target-(here()+4+behind));if(d!=static_cast<int32_t>(d))ok=false;u32(static_cast<uint32_t>(d));
    }
    void jump(uint64_t target) {put(0xE9);rel(target);}
    uint8_t *far_if(uint8_t cc) {put(0x0F);put(cc);uint8_t *p=at;u32(0);return p;}      // jcc rel32, the target set later
    void to_here(uint8_t *p) {const int32_t d=static_cast<int32_t>(at-(p+4));if(ok)memcpy(p,&d,4);}
    void align() {while((reinterpret_cast<uintptr_t>(at)&15) && ok)put(0xCC);}
    // reg op [rip+x]: op 03 add, 2B sub, 3B cmp, 8B mov, 8D lea
    void rip64(uint8_t op,unsigned reg,uint64_t cell) {put(static_cast<uint8_t>(0x48|(reg>7?4:0)));put(op);put(static_cast<uint8_t>(5|(reg&7)<<3));rel(cell);}
};
// The numbers that find a record of ours; floor: between the original's last number and `first` stand numbers of nobody (the tactics, extra_tactics.h).
struct Range {unsigned first,last,size;bool floor;};
// `site` = where the first byte of the place is, `next` = behind it; both as addresses of the running image.
inline uint64_t emit_branch(Emit &e,const Branch &b,uint64_t site,uint64_t data,uint64_t world_cell,const Range &m={First,Last,ObjectSize,false}) {
    const auto limit=[&](uint32_t v) {if(b.num>7)e.put(0x41);e.put(0x81);e.put(static_cast<uint8_t>(0xF8|(b.num&7)));e.u32(v);};
    e.align();const uint64_t first=e.here(),next=site+b.len;
    uint8_t *under=nullptr;if(m.floor && b.anew!=2) {limit(m.first);under=e.far_if(0x82);}
    limit(b.anew==2?m.first:m.last);                                                                     // cmp num,1355: above it nobody's (as before: entry 0)
    uint8_t *old=e.far_if(b.anew==2?0x82:0x87);                                                          // no limit in front of the place: cmp num,356, the original's below it
    if(b.num>7 || b.dst>7)e.put(static_cast<uint8_t>(0x40|(b.dst>7?4:0)|(b.num>7?1:0)));
    e.put(0x69);e.put(static_cast<uint8_t>(0xC0|(b.dst&7)<<3|(b.num&7)));e.u32(m.size);                   // imul dst,num,E8h
    e.rip64(0x03,b.dst,data+offsetof(Data,vbase));                                                       // add dst,[vbase]
    if(b.anew==1 && b.world!=b.dst) {e.put(b.before,3);e.rel(world_cell);}                               // the world's register as the original leaves it
    e.jump(next);
    e.to_here(old);if(under)e.to_here(under);
    const uint8_t *was=reinterpret_cast<const uint8_t *>(b.before);unsigned from=0;
    if(b.anew==1) {e.put(was,3);e.rel(world_cell);from=7;}                                                  // mov world,[rip+..]: the same cell from here
    e.put(was+from,b.len-from);e.jump(next);
    return first;
}
inline uint64_t emit_number(Emit &e,const Number &n,uint64_t site,uint64_t data) {
    e.align();const uint64_t first=e.here(),next=site+n.len;
    e.rip64(0x3B,n.obj,data+offsetof(Data,lo));uint8_t *below=e.far_if(0x82);
    e.rip64(0x3B,n.obj,data+offsetof(Data,hi));uint8_t *above=e.far_if(0x83);
    e.rip64(0x2B,n.obj,data+offsetof(Data,vbase));e.jump(next);
    e.to_here(below);e.to_here(above);e.put(n.before,n.len);e.jump(next);
    return first;
}
// ---- the places with a shape of their own (function id and offset in native_extra_traits.inl)
enum Own : unsigned {AskSlot,HasTrait,Radius,Alive,KindA,KindB,Troops,OwnCount};
// 2320AF, the only way out of 232030(officer, slot) with a number: movzx eax,word [rdi+rbx*2+118h]. rdi = officer, rbx = slot 0..8. rcx, rdx are
// the function's own there. The slot limit (5, with traits9 9) stands right before it.
inline uint64_t emit_ask(Emit &e,uint64_t next,uint64_t data) {
    e.align();const uint64_t first=e.here();
    static const uint8_t slot[]={0x0F,0xB7,0x84,0x5F,0x18,0x01,0x00,0x00,0x0F,0xB7,0x4F,0x10,0x81,0xF9};   // movzx eax,[slot]; movzx ecx,word [rdi+10h]; cmp ecx,
    e.hex(slot);e.u32(People);uint8_t *out=e.far_if(0x83);
    static const uint8_t find[]={0xC1,0xE1,0x06,0x8D,0x0C,0x99};e.hex(find);                                // shl ecx,6; lea ecx,[rcx+rbx*4]
    e.rip64(0x03,1,data+offsetof(Data,rows));
    static const uint8_t cell[]={0x8B,0x09,0x66,0x3B,0xC8};e.hex(cell);uint8_t *other=e.far_if(0x85);       // mov ecx,[rcx]; cmp cx,ax; jne
    static const uint8_t take[]={0xC1,0xE9,0x10,0x0F,0x45,0xC1};e.hex(take);                                // shr ecx,16; cmovnz eax,ecx
    e.to_here(out);e.to_here(other);e.jump(next);
    return first;
}
// 234746 in 2346A0(officer, number): je found; inc rbx; add rdi,2. eax = the slot's number, ebp = the one asked for, r14 = officer, rbx = slot,
// rdi = &slot. A number of ours is held when our row says so for the number the slot holds.
inline uint64_t emit_has(Emit &e,uint64_t found,uint64_t next,uint64_t data) {
    e.align();const uint64_t first=e.here();
    uint8_t *yes=e.far_if(0x84);
    static const uint8_t mine[]={0x81,0xFD};e.hex(mine);e.u32(First);uint8_t *no=e.far_if(0x82);              // cmp ebp,356; jb
    static const uint8_t person[]={0x41,0x0F,0xB7,0x4E,0x10,0x81,0xF9};e.hex(person);e.u32(People);uint8_t *no2=e.far_if(0x83);
    static const uint8_t find[]={0xC1,0xE1,0x06,0x8D,0x0C,0x99};e.hex(find);
    e.rip64(0x03,1,data+offsetof(Data,rows));
    static const uint8_t cell[]={0x8B,0x09,0x66,0x3B,0x0F};e.hex(cell);uint8_t *no3=e.far_if(0x85);          // mov ecx,[rcx]; cmp cx,[rdi]; jne
    static const uint8_t same[]={0xC1,0xE9,0x10,0x3B,0xCD};e.hex(same);uint8_t *yes2=e.far_if(0x84);          // shr ecx,16; cmp ecx,ebp; je
    e.to_here(no);e.to_here(no2);e.to_here(no3);
    static const uint8_t step[]={0x48,0xFF,0xC3,0x48,0x83,0xC7,0x02};e.hex(step);e.jump(next);
    e.to_here(yes);e.to_here(yes2);e.jump(found);
    return first;
}
// `cmp r,63h; ja out` behind number-256: the new traits 256..355, ours belong to them (22DE57 the radius is the condition's value).
inline uint64_t emit_new_range(Emit &e,unsigned reg,uint64_t out,uint64_t next) {
    e.align();const uint64_t first=e.here();
    if(reg==0)e.put(0x3D);else {e.put(0x81);e.put(static_cast<uint8_t>(0xF8|reg));}e.u32(Last-256);
    e.put(0x0F);e.put(0x87);e.rel(out);e.jump(next);
    return first;
}
// 235C49: cmp eax,63h; ja alive, edx = the trait's number, eax = it - 256. A new trait without an effect is no trait; one of the original always is (황건, 조정 and
// others work by their number and have no effect), and so is what was made after one. Both ways out set eax anew and leave edx alone.
inline uint64_t emit_alive(Emit &e,uint64_t alive,uint64_t next,uint64_t data) {
    e.align();const uint64_t first=e.here();
    e.put(0x3D);e.u32(Last-256);e.put(0x0F);e.put(0x87);e.rel(alive);
    e.put(0x81);e.put(0xFA);e.u32(First);e.put(0x0F);e.put(0x82);e.rel(next);                             // cmp edx,356; jb: the original's new ones
    static const uint8_t whole[]={0x8B,0xD2};e.hex(whole);e.rip64(0x8D,0,data+offsetof(Data,base_of));        // mov edx,edx; lea rax,[base_of]
    static const uint8_t base[]={0x66,0x83,0x3C,0x50,0x00,0x0F,0x85};e.hex(base);e.rel(alive);               // cmp word [rax+rdx*2],0; jne
    e.jump(next);
    return first;
}
// 2ED3A7 / 2F4E89: cmp ecx,63h; jbe take, with eax = 232030's answer and ecx = it - 256. They look for one of four traits of the original by
// number (97h and every new trait: compared by value; 9Dh, A3h, CCh: at once). One made after one of the last three counts as that one.
inline uint64_t emit_kind(Emit &e,uint64_t take,uint64_t next,uint64_t data) {
    e.align();const uint64_t first=e.here();
    e.put(0x81);e.put(0xF9);e.u32(Last-256);e.put(0x0F);e.put(0x87);e.rel(next);                            // no new trait: as before
    e.put(0x3D);e.u32(First);e.put(0x0F);e.put(0x82);e.rel(take);                                         // the original's new ones
    e.put(0x52);e.rip64(0x8D,2,data+offsetof(Data,base_of));                                             // push rdx; lea rdx,[base_of]
    static const uint8_t load[]={0x8B,0xC8,0x0F,0xB7,0x0C,0x4A,0x5A};e.hex(load);                           // mov ecx,eax; movzx ecx,word [rdx+rcx*2]; pop rdx
    for(uint32_t t:{0x9Du,0xA3u,0xCCu}) {
        e.put(0x81);e.put(0xF9);e.u32(t);uint8_t *not_it=e.far_if(0x85);
        e.put(0xB8);e.u32(t);e.jump(next);e.to_here(not_it);
    }
    e.jump(take);
    return first;
}
// 2B4EFD: cmp eax,163h; jg after, eax = the trait's number, not below 256. The troops a new trait gives are added before the limit of 20,000, the
// others' behind it: one of ours counts as the trait it was made after, without a base as a new one.
inline uint64_t emit_troops(Emit &e,uint64_t after,uint64_t next,uint64_t data) {
    e.align();const uint64_t first=e.here();
    e.put(0x3D);e.u32(First);e.put(0x0F);e.put(0x82);e.rel(next);                                         // cmp eax,356; jb: the original's new ones
    e.put(0x3D);e.u32(Last);e.put(0x0F);e.put(0x87);e.rel(after);
    static const uint8_t whole[]={0x8B,0xC0};e.hex(whole);e.rip64(0x8D,1,data+offsetof(Data,base_of));        // mov eax,eax; lea rcx,[base_of]
    static const uint8_t base[]={0x0F,0xB7,0x04,0x41,0xFF,0xC8,0x3D,0xFE,0x00,0x00,0x00,0x0F,0x86};e.hex(base);e.rel(after);  // movzx eax,word [rcx+rax*2]; dec eax; cmp eax,254; jbe
    e.jump(next);
    return first;
}
}
