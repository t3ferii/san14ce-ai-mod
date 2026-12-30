#pragma once
// Tactics 256..1255 beside the original's 200 (traits1227-6; docs/TRAIT_TACTIC_FORMATION_RESEARCH.md 2), the sister of extra_traits.h: the tables and the relays'
// machine code, without Windows and without the game, so that the fixture runs what the package installs.
//
// The rule of it: a byte of the game never holds a number of ours. An officer's ten slots (+130h) and an army's three (+1Dh) hold the base, the tactic of the
// original ours was made after (0 = none); our cell for the same slot names the base and ours, and counts only while the slot still holds that base. Numbers travel
// as 32 bits between the places below (the flow of the number is closed: seven stores of a byte in the whole code, of which two can meet one of ours).
// 201..255 stay nobody's: a byte that is no tactic of the original reads entry 0, as before.
#include "extra_traits.h"
namespace extra_tactics {
using extra_traits::Branch;using extra_traits::Number;using extra_traits::Limit;using extra_traits::Emit;
constexpr unsigned First=256,Last=1255,Count=Last-First+1,ObjectSize=0x90,Original=200,People=8192,Slots=10,RowCells=16,Armies=501,ArmySlots=3,ArmyCells=4,ArmyShift=9;
constexpr unsigned SlotAt=0x130,ArmySlotAt=0x1D,NumberAt=0x10,ArmyTable=0x7E838;
struct Cell {uint16_t base,extra;};
struct Row {Cell slot[RowCells];};               // of an officer, by his number: 64 bytes, the relays shift
struct ArmyRow {Cell slot[ArmyCells];};          // of an army, by its place in the table
static_assert(sizeof(Row)==64 && sizeof(ArmyRow)==16,"the relays' shifts");
struct Data {                                    // near the image: what the relays read
    uint64_t vbase,lo,hi;                        // as in extra_traits::Data, whose relays read them here
    uint64_t rows,armies,table,next;             // table: base_at; next: the function a loop's end asks for the next number
    uint16_t base_of[Last+1];
    uint32_t base_at[Count*9];                   // by 16 bytes of our records: the base's number * 90h, the difference the original divides
};
static_assert(offsetof(Data,vbase)==offsetof(extra_traits::Data,vbase) && offsetof(Data,lo)==offsetof(extra_traits::Data,lo) && offsetof(Data,hi)==offsetof(extra_traits::Data,hi),"shared relays");
inline bool ours(unsigned n) {return n-First<Count;}
inline void set_base(Data &d,unsigned n,unsigned base) {d.base_of[n]=static_cast<uint16_t>(base);for(unsigned k=0;k<9;++k)d.base_at[(n-First)*9+k]=base*ObjectSize;}
// What the slots of one officer say with his cells: a number of ours while the slot holds its base.
inline unsigned slot_number(const Row &r,const uint8_t *slots,unsigned k) {const Cell &c=r.slot[k];return c.extra && c.base==slots[k]?c.extra:slots[k];}
// The smallest number of ours from `from` on that he has, 0 = none: the loops over the numbers go on with it behind the original's last one.
inline unsigned next_held(const Row &r,const uint8_t *slots,unsigned from) {
    unsigned best=0;
    for(unsigned k=0;k<Slots;++k) {const unsigned n=slot_number(r,slots,k);if(ours(n) && n>=from && (!best || n<best))best=n;}
    return best;
}
// ---- the relays with a shape of their own. All of them leave every register alone but the ones they answer in, unless it is said.
inline void rm(Emit &e,uint8_t op,unsigned reg,unsigned r) {if(reg>7 || r>7)e.put(static_cast<uint8_t>(0x40|(reg>7?4:0)|(r>7?1:0)));e.put(op);e.put(static_cast<uint8_t>(0xC0|(reg&7)<<3|(r&7)));}      // op reg32,r32
inline void cmovnz(Emit &e,unsigned reg,unsigned r) {if(reg>7 || r>7)e.put(static_cast<uint8_t>(0x40|(reg>7?4:0)|(r>7?1:0)));e.put(0x0F);e.put(0x45);e.put(static_cast<uint8_t>(0xC0|(reg&7)<<3|(r&7)));}
inline void limit(Emit &e,unsigned r,uint32_t v) {if(r>7)e.put(0x41);e.put(0x81);e.put(static_cast<uint8_t>(0xF8|(r&7)));e.u32(v);}                                                              // cmp r32,v
constexpr unsigned Rax=0,Rcx=1,Rdx=2,Rbx=3,Rsp=4,Rbp=5,Rsi=6,Rdi=7,X8=8,X9=9,X14=14,X15=15;   // x8.. = r8..
// Object -> the base's number * 90h, in the register the original subtracts in (22BE7C, 235097: rcx both times).
inline uint64_t emit_base(Emit &e,const Number &n,uint64_t site,uint64_t data) {
    e.align();const uint64_t first=e.here(),next=site+n.len;const uint8_t low=n.obj&7,ext=n.obj>7;if(low==4 || low==5)e.ok=false;
    e.rip64(0x3B,n.obj,data+offsetof(Data,lo));uint8_t *below=e.far_if(0x82);
    e.rip64(0x3B,n.obj,data+offsetof(Data,hi));uint8_t *above=e.far_if(0x83);
    e.rip64(0x2B,n.obj,data+offsetof(Data,lo));
    e.put(static_cast<uint8_t>(0x48|(ext?1:0)));e.put(0xC1);e.put(static_cast<uint8_t>(0xE8|low));e.put(2);         // shr obj,2: four bytes a 16
    e.rip64(0x03,n.obj,data+offsetof(Data,table));
    if(ext)e.put(0x45);e.put(0x8B);e.put(static_cast<uint8_t>(low<<3|low));                                   // mov obj32,[obj]
    e.jump(next);
    e.to_here(below);e.to_here(above);e.put(n.before,n.len);e.jump(next);
    return first;
}
// 22BDA3, 22BEB0 in 22BD60(officer, slot): movzx out,byte [r14+officer+130h]. r14 = slot. rdx is the function's own at both.
inline uint64_t emit_slot(Emit &e,const char *before,unsigned len,unsigned officer,unsigned out,uint64_t next,uint64_t data) {
    e.align();const uint64_t first=e.here();e.put(before,len);
    e.put(0x0F);e.put(0xB7);e.put(static_cast<uint8_t>(0x50|officer));e.put(NumberAt);if(officer>7 || officer==4)e.ok=false;    // movzx edx,word [officer+10h]
    limit(e,Rdx,People);uint8_t *a=e.far_if(0x83);limit(e,X14,Slots);uint8_t *b=e.far_if(0x83);
    static const uint8_t row[]={0xC1,0xE2,0x04};e.hex(row);rm(e,0x03,Rdx,X14);static const uint8_t cell[]={0x48,0xC1,0xE2,0x02};e.hex(cell);
    e.rip64(0x03,Rdx,data+offsetof(Data,rows));
    static const uint8_t load[]={0x8B,0x12,0x66};e.hex(load);rm(e,0x3B,Rdx,out);uint8_t *c=e.far_if(0x85);      // mov edx,[rdx]; cmp dx,out16; jne
    static const uint8_t half[]={0xC1,0xEA,0x10};e.hex(half);cmovnz(e,out,Rdx);                                // shr edx,16; cmovnz out,edx
    e.to_here(a);e.to_here(b);e.to_here(c);e.jump(next);
    return first;
}
// cmp eax,<200>; cmovg eax,<200> in front of a store: one of ours goes on as it is.
inline uint64_t emit_keep(Emit &e,const char *before,unsigned len,uint64_t next) {
    e.align();const uint64_t first=e.here();
    limit(e,Rax,First);uint8_t *a=e.far_if(0x82);limit(e,Rax,Last);uint8_t *b=e.far_if(0x87);e.jump(next);
    e.to_here(a);e.to_here(b);e.put(before,len);e.jump(next);
    return first;
}
// eax = a number -> al = what the slot gets, r8d = its cell (0 for one of the original's). r9 is used.
inline void emit_split(Emit &e,uint64_t data) {
    static const uint8_t none[]={0x45,0x33,0xC0};e.hex(none);                                                 // xor r8d,r8d
    limit(e,Rax,First);uint8_t *a=e.far_if(0x82);limit(e,Rax,Last);uint8_t *b=e.far_if(0x87);
    rm(e,0x8B,X9,Rax);e.rip64(0x8D,X8,data+offsetof(Data,base_of));
    static const uint8_t base[]={0x43,0x0F,0xB7,0x04,0x48};e.hex(base);                                       // movzx eax,word [r8+r9*2]
    rm(e,0x8B,X8,X9);static const uint8_t high[]={0x41,0xC1,0xE0,0x10};e.hex(high);rm(e,0x0B,X8,Rax);            // mov r8d,r9d; shl r8d,16; or r8d,eax
    e.to_here(a);e.to_here(b);
}
// 1F1BA2 in 1F18E0 (an officer learns: all his tactics are written anew from the first slot on): mov [rsi+rcx+130h],al. rcx = officer, rsi = slot; the registers a
// call does not keep are free there.
inline uint64_t emit_learn(Emit &e,const char *before,unsigned len,uint64_t next,uint64_t data) {
    e.align();const uint64_t first=e.here();emit_split(e,data);e.put(before,len);
    static const uint8_t number[]={0x0F,0xB7,0x51,NumberAt};e.hex(number);                                    // movzx edx,word [rcx+10h]
    limit(e,Rdx,People);uint8_t *a=e.far_if(0x83);limit(e,Rsi,Slots);uint8_t *b=e.far_if(0x83);
    static const uint8_t row[]={0xC1,0xE2,0x04,0x03,0xD6,0x48,0xC1,0xE2,0x02};e.hex(row);                       // shl edx,4; add edx,esi; shl rdx,2
    e.rip64(0x03,Rdx,data+offsetof(Data,rows));static const uint8_t put[]={0x44,0x89,0x02};e.hex(put);          // mov [rdx],r8d
    e.to_here(a);e.to_here(b);e.jump(next);
    return first;
}
// rdx = the cell of the army's slot; the branch is taken when it is none of the table's armies.
inline uint8_t *emit_army_cell(Emit &e,unsigned army,unsigned slot,uint64_t data,uint64_t world_cell) {
    e.rip64(0x8B,Rdx,world_cell);static const uint8_t first[]={0x48,0x8B,0x92};e.hex(first);e.u32(ArmyTable);static const uint8_t neg[]={0x48,0xF7,0xDA};e.hex(neg);   // mov rdx,[rdx+table]; neg rdx
    e.put(static_cast<uint8_t>(0x48|(army>7?1:0)));e.put(0x03);e.put(static_cast<uint8_t>(0xD0|(army&7)));         // add rdx,army
    static const uint8_t size[]={0x48,0xC1,0xEA,ArmyShift,0x48,0x81,0xFA};e.hex(size);e.u32(Armies);uint8_t *none=e.far_if(0x83);
    static const uint8_t row[]={0xC1,0xE2,0x02};e.hex(row);rm(e,0x03,Rdx,slot);static const uint8_t cell[]={0x48,0xC1,0xE2,0x02};e.hex(cell);
    e.rip64(0x03,Rdx,data+offsetof(Data,armies));
    return none;
}
// 2D4F67 in 2D4C80 (an army is made): mov [r15+rsi+1Dh],al. rsi = army, r15 = slot 0..2.
inline uint64_t emit_army_store(Emit &e,const char *before,unsigned len,uint64_t next,uint64_t data,uint64_t world_cell) {
    e.align();const uint64_t first=e.here();static const uint8_t keep[]={0x52,0x41,0x50,0x41,0x51};e.hex(keep);         // push rdx; push r8; push r9
    emit_split(e,data);e.put(before,len);uint8_t *none=emit_army_cell(e,Rsi,X15,data,world_cell);
    static const uint8_t put[]={0x44,0x89,0x02};e.hex(put);e.to_here(none);
    static const uint8_t back[]={0x41,0x59,0x41,0x58,0x5A};e.hex(back);e.jump(next);
    return first;
}
// 232DF0 (232DC0, the tactics of an army), 8FD856 (8FD800, a row of its window): movzx out,byte [army+slot+1Dh].
inline uint64_t emit_army_ask(Emit &e,const char *before,unsigned len,unsigned army,unsigned slot,unsigned out,uint64_t next,uint64_t data,uint64_t world_cell) {
    e.align();const uint64_t first=e.here();if(out==army || out==slot || out==Rdx || army==Rdx || slot==Rdx)e.ok=false;
    e.put(before,len);e.put(0x52);uint8_t *none=emit_army_cell(e,army,slot,data,world_cell);
    static const uint8_t load[]={0x8B,0x12,0x66};e.hex(load);rm(e,0x3B,Rdx,out);uint8_t *other=e.far_if(0x85);
    static const uint8_t half[]={0xC1,0xEA,0x10};e.hex(half);cmovnz(e,out,Rdx);
    e.to_here(none);e.to_here(other);e.put(0x5A);e.jump(next);
    return first;
}
// The end of a loop `for(n=1;n<200;++n)` over the tactics of one officer: behind the original's last number it goes on with those of ours he has, one after the
// other, and not through all thousand of them (D1120 and D3C70 choose for every army of the computer).
struct Loop {unsigned id,at;unsigned char len;const char *before;unsigned start,top;unsigned char where,officer_reg;unsigned char number,second;const char *between;unsigned char many;};
inline uint64_t emit_loop(Emit &e,const Loop &l,uint64_t start,uint64_t next,uint64_t data) {
    e.align();const uint64_t first=e.here();constexpr unsigned Pushed=96;
    e.put(l.between,l.many);limit(e,l.number,l.top);e.put(0x0F);e.put(0x8C);e.rel(start);
    static const uint8_t keep[]={0x50,0x51,0x52,0x41,0x50,0x41,0x51,0x41,0x52,0x41,0x53,0x48,0x83,0xEC,0x28};e.hex(keep);           // push rax,rcx,rdx,r8..r11; sub rsp,28h
    if(!l.where) {e.put(static_cast<uint8_t>(0x48|(l.officer_reg>7?1:0)));e.put(0x8B);e.put(static_cast<uint8_t>(0xC8|(l.officer_reg&7)));}   // mov rcx,officer
    else if(l.where==1) {static const uint8_t sp[]={0x48,0x8B,0x8C,0x24};e.hex(sp);e.u32(l.officer_reg+Pushed);}                    // mov rcx,[rsp+..]
    else {static const uint8_t bp[]={0x48,0x8B,0x8D};e.hex(bp);e.u32(l.officer_reg);}                                              // mov rcx,[rbp+..]
    rm(e,0x8B,Rdx,l.number);e.put(0xFF);e.put(0x15);e.rel(data+offsetof(Data,next));                                             // mov edx,n; call [next]
    e.put(0x85);e.put(0xC0);cmovnz(e,l.number,Rax);if(l.second!=255)cmovnz(e,l.second,Rax);                                     // test eax,eax; the rest leaves the flags alone
    static const uint8_t back[]={0x48,0x8D,0x64,0x24,0x28,0x41,0x5B,0x41,0x5A,0x41,0x59,0x41,0x58,0x5A,0x59,0x58};e.hex(back);
    e.put(0x0F);e.put(0x85);e.rel(start);e.jump(next);
    return first;
}
}
