#pragma once
// Base (city/gate) number extension model, stages 1-4 of docs/BASE_EXT_PLAN.md (user 2026-12-17 「확장표를 짜면 되잖아」「1234 까지해줘」).
// Pure logic, no game memory: the native hooks (not written yet, need byte checks on the PC) call these functions so the rules live in one
// place and tests/base_ext_model_fixture.cpp can check them on any compiler.
//
// Original facts (San14Library data_loaders.md section 6, 2026-12-17):
//  - base number = building table slot: 0 none, 1..0x33 city (233FF0), 0x34..0x3D gate (234570), 0x3E.. facility. No kind field.
//  - world init 328390 allocates one block each: cities 0x34 x 0x168, gates 0xB x 0xC0, buildings 0xBB9 x 0x20, and fills the pointer
//    tables world+0xDD38 (52), +0xDED8 (11), +0x6DA98 (3001). Object -> number is pointer subtraction from table[0]: cities only in
//    224C00 224DA0 225860 22F5B0 234950 234B20 2355E0, gates in 2258C0 22F7D0 2359B0, buildings in 22F930 233FF0 234570 (scan 2026-12-17).
//  - 328390 runs once at start-up (153150 App Low -> 335910 -> 31C800 -> 328390). The mod's hooks come from another thread, and the
//    order is not fixed (one PC run had hooks first, docs/BASE_EXT_PC_CHECK.md 2). So the original blocks are never grown: extension
//    objects live in blocks of their own, made on the game thread when an extension scenario starts (constructors 222420 city /
//    222BB0 gate, one destructor signature for 223620 / 223980), and the hooked functions above learn those blocks (number_of_city /
//    gate_slot_of). Hooks read the world pointer on every call and fall back to the original when it is 0.
//  - alive (2355E0 city / 2359B0 gate, PC 2026-12-17): number != 0, building +0x4E alive (235B60: cell != 0, +0x10 < 0xBD10,
//    +0x12 != 0) and +0x69 == 0. A new object is dead until those fields are set (base_alive / ext_alive_fields).
//  - gate number = gate slot + 0x33 (23FD60).
//  - officer location +0xE4 (u16): 1..0x33 city, 0x34..0x3D gate, 0x3E..0x231 troop 1..500, 0x232..0x425 area 1..500.
//  - u8 fields: area owner +0x35 (242340 clamps to 0x33), adjacency u8x10, force attack request +0x160, scenario officer +0x9F.
// Extension: new bases take 62..255 (fits every u8 field). Only a scenario that declares extension bases turns this on; every original
// scenario and save keeps 1..61 and never reaches the extension paths.
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace base_ext {
constexpr unsigned kCityLast=0x33, kGateFirst=0x34, kGateLast=0x3D, kGateOffset=0x33;
constexpr unsigned kFirstExt=0x3E, kLastExt=0xFF;                       // 62..255
constexpr unsigned kOrigCitySlots=0x34, kOrigGateSlots=0xB, kBuildingSlots=0xBB9;
constexpr unsigned kCitySlots=kLastExt+1;                               // city n lives in city slot n
constexpr unsigned kGateSlots=kLastExt-kGateOffset+1;                    // gate n lives in gate slot n-0x33 (0xCD)
constexpr unsigned kCityStride=0x168, kGateStride=0xC0, kBuildingStride=0x20;
// Block sizes as 328390 asks the allocator for them: objects + 0x40 (an 8-byte count at the start, objects from +8; the other 0x38 bytes
// are asked for by the original too and their use is not known, so the grown block keeps the same 0x40).
constexpr std::size_t block_bytes(unsigned count,unsigned stride) {return 0x40+std::size_t(count)*stride;}
static_assert(block_bytes(kOrigCitySlots,kCityStride)==0x4960,"original city block");
static_assert(block_bytes(kOrigGateSlots,kGateStride)==0x880,"original gate block");
static_assert(block_bytes(kBuildingSlots,kBuildingStride)==0x17760,"original building block");
// Extension blocks (not the original ones): one object for every number 62..255, cities and gates in separate blocks.
constexpr unsigned kExtCount=kLastExt-kFirstExt+1;                      // 194
constexpr unsigned kExtGateSlotFirst=kFirstExt-kGateOffset;              // 0xB: gate slot of base 62
// Index of p in a block of count objects of size stride starting at first, or -1 (outside or not on an object start).
inline int index_in_block(std::uintptr_t first,unsigned stride,unsigned count,std::uintptr_t p) {
    if(!first || p<first)return -1;
    std::uintptr_t d=p-first;
    if(d%stride || d/stride>=count)return -1;
    return int(d/stride);
}
// 22F5B0 and the six inline copies: original block first, then the extension block, then the original formula unchanged.
inline long long number_of_city(std::uintptr_t orig_first,std::uintptr_t ext_first,std::uintptr_t p) {
    int i=index_in_block(ext_first,kCityStride,kExtCount,p);
    if(i>=0)return kFirstExt+i;
    return (long long)(p-orig_first)/(long long)kCityStride;
}
// 22F7D0 and the two inline copies: returns the gate slot (number - 0x33) like the original.
inline long long gate_slot_of(std::uintptr_t orig_first,std::uintptr_t ext_first,std::uintptr_t p) {
    int i=index_in_block(ext_first,kGateStride,kExtCount,p);
    if(i>=0)return kExtGateSlotFirst+i;
    return (long long)(p-orig_first)/(long long)kGateStride;
}
// 22F930 / 233FF0 / 234570: building object -> building slot. The building block never grows, so this is the original formula (the original
// keeps the low 32 bits).
inline unsigned building_slot_of(std::uintptr_t first,std::uintptr_t p) {return unsigned((long long)(p-first)>>5);}
static_assert(kBuildingStride==1u<<5,"building slot shift");
// 235B60 building alive and 2355E0 / 2359B0 base alive, as the original checks them (no hook needed for these three).
constexpr unsigned kNoCell=0xBD10;
inline bool building_alive(unsigned cell_slot,unsigned pos,unsigned kind) {return cell_slot!=0 && pos<kNoCell && kind!=0;}
inline bool base_alive(long long number,bool building_ok,unsigned flag69) {return std::uint32_t(number)!=0 && building_ok && flag69==0;}
// Fields that make extension base n alive: object +0x4E = n (u8 low byte is n itself), +0x69 = 0, building n +0x10 = pos, +0x12 = 1 city / 2 gate.
struct AliveFields {unsigned building,flag69,pos,kind;};
inline bool ext_alive_fields(unsigned n,bool gate,unsigned pos,AliveFields &f) {
    if(n<kFirstExt || n>kLastExt || pos>=kNoCell)return false;
    f={n,0,pos,gate?2u:1u};
    return true;
}
// Officer location: troops and areas keep their original values, extension bases go after the last area.
constexpr unsigned kLocTroopFirst=0x3E, kLocTroopLast=0x231, kLocAreaFirst=0x232, kLocAreaLast=0x425;
constexpr unsigned kLocExtFirst=kLocAreaLast+1;                          // 0x426 = base 62
constexpr unsigned kLocExtLast=kLocExtFirst+(kLastExt-kFirstExt);        // 0x4E7 = base 255
// Target kinds as the game writes them (army +0x38, 16FA40).
enum Kind:unsigned char {None=0,City=5,Gate=6,Area=0xB,Troop=0x1B};

struct Table {
    Kind kind[kLastExt+1]{};      // kind of every base number while extension is on (0..61 copied from the original split)
    bool on=false;
    void reset() {std::memset(kind,0,sizeof kind);on=false;}
    // Original split, used when extension is off and for 1..61 when it is on.
    static Kind original(unsigned n) {return n>=1 && n<=kCityLast?City:n>=kGateFirst && n<=kGateLast?Gate:None;}
    void begin() {reset();for(unsigned n=0;n<kFirstExt;++n)kind[n]=original(n);on=true;}
    // Adds an extension base. Refuses numbers outside 62..255 and numbers already taken.
    bool add(unsigned n,Kind k) {
        if(!on || n<kFirstExt || n>kLastExt || kind[n]!=None || (k!=City && k!=Gate))return false;
        kind[n]=k;return true;
    }
    Kind of(unsigned n) const {return on?(n<=kLastExt?kind[n]:None):original(n);}
    bool is_city(unsigned n) const {return of(n)==City;}
    bool is_gate(unsigned n) const {return of(n)==Gate;}
    bool is_base(unsigned n) const {Kind k=of(n);return k==City || k==Gate;}
    bool is_ext(unsigned n) const {return on && n>=kFirstExt && n<=kLastExt && is_base(n);}
    unsigned count(Kind k) const {unsigned c=0;for(unsigned n=1;n<=kLastExt;++n)c+=of(n)==k;return c;}
    unsigned last_used() const {unsigned m=0;for(unsigned n=1;n<=kLastExt;++n)if(is_base(n))m=n;return m;}
};

// 233FF0 / 234570 replacements: building slot -> city / gate.
inline bool building_is_city(const Table &t,unsigned slot) {return t.is_city(slot);}
inline bool building_is_gate(const Table &t,unsigned slot) {return t.is_gate(slot);}
// 2DAE00 picks the first slot that is neither; with extension on, slots 62..255 that hold no base are still free for facilities.
inline bool building_free_for_facility(const Table &t,unsigned slot) {return slot>0 && slot<kBuildingSlots && !t.is_base(slot);}

// Pointer table slot for a base number: city table index, gate table index, or -1. Gate n -> n-0x33 as 23FD60 / 22BF70.
inline int city_slot(const Table &t,unsigned n) {return t.is_city(n)?int(n):-1;}
inline int gate_slot(const Table &t,unsigned n) {return t.is_gate(n)?int(n-kGateOffset):-1;}
// What the original pattern "n < 0x34 ? table[n] : table[0]" should read with extension on: n for a city, 0 otherwise (same fallback).
inline unsigned city_index_or0(const Table &t,unsigned n) {return t.is_city(n)?n:0;}
inline unsigned gate_index_or0(const Table &t,unsigned gslot) {unsigned n=gslot+kGateOffset;return gslot>0 && t.is_gate(n)?gslot:0;}

// 32E3B0: number -> base. Original: 0 -> city table 0, n < 0x3E -> list search by +0x4E (first list entry when missing), else first entry.
// Returns the city/gate slot to read, or a code telling the hook to keep the original answer.
enum class Lookup {CityZero,CitySlot,GateSlot,Original};
struct LookupResult {Lookup how;unsigned slot;};
inline LookupResult lookup(const Table &t,unsigned n) {
    if(n==0)return {Lookup::CityZero,0};
    if(t.is_ext(n))return t.is_city(n)?LookupResult{Lookup::CitySlot,n}:LookupResult{Lookup::GateSlot,n-kGateOffset};
    return {Lookup::Original,0};
}

// 22BF70: officer +0xE2 (home base, u16) -> (kind, id). Original: 1..0x33 (5,n), 0x34..0x3D (6,n-0x33), else (5,0).
struct KindId {Kind kind;unsigned id;};
inline KindId home_kind(const Table &t,unsigned e2) {
    if(t.is_city(e2))return {City,e2};
    if(t.is_gate(e2))return {Gate,e2-kGateOffset};
    return {City,0};
}

// Officer location +0xE4. encode: what to store for a base; decode: what 233600 / 233700 / 2ABBB0 should see.
inline unsigned location_of_base(const Table &t,unsigned n) {
    if(!t.is_base(n))return 0;
    return n<kFirstExt?n:kLocExtFirst+(n-kFirstExt);
}
struct Loc {Kind kind;unsigned id;};   // id: base number for City/Gate (not the gate slot), troop 1..500, area 1..500
inline Loc decode_location(const Table &t,unsigned v) {
    if(v>=1 && v<=kGateLast)return {Table::original(v),v};
    if(v>=kLocTroopFirst && v<=kLocTroopLast)return {Troop,v-(kLocTroopFirst-1)};
    if(v>=kLocAreaFirst && v<=kLocAreaLast)return {Area,v-(kLocAreaFirst-1)};
    if(t.on && v>=kLocExtFirst && v<=kLocExtLast) {
        unsigned n=kFirstExt+(v-kLocExtFirst);
        if(t.is_base(n))return {t.of(n),n};
    }
    return {None,0};
}
// 2437C0 writes with an upper bound of 0x425; with extension on the bound becomes the last extension location.
inline unsigned location_cap(const Table &t) {return t.on?kLocExtLast:kLocAreaLast;}

// 242340: area owner +0x35 (u8) is clamped to 0..0x33 and officer +0xE2 to 0..0x3D. With extension on, an extension city is kept.
inline unsigned clamp_area_owner(const Table &t,int n) {
    if(n<0)return 0;
    if(unsigned(n)<=kCityLast)return unsigned(n);
    return t.is_city(unsigned(n))?unsigned(n):kCityLast;
}
inline unsigned clamp_home(const Table &t,int n) {
    if(n<0)return 0;
    if(unsigned(n)<=kGateLast)return unsigned(n);
    return t.is_base(unsigned(n))?unsigned(n):kGateLast;
}
// "+0x35 < 0x34" (104 functions): is this area owner a city whose table slot may be read.
inline bool area_owner_is_city(const Table &t,unsigned owner) {return owner<kOrigCitySlots || t.is_city(owner);}

// 2AEC00 reads a 61x61 u16 table at [(a-1)*61+(b-1)] with no bounds check. Only original pairs may use it; any pair with an extension
// base goes to the path search branch the function already has for "no table".
inline bool distance_table_ok(unsigned a,unsigned b) {return a>=1 && a<=kGateLast && b>=1 && b<=kGateLast;}
// 32D90 marks bases in a per-force work row 0x3E wide: extension bases have no column.
inline bool work_row_ok(unsigned n) {return n<kFirstExt;}

// Facilities that a scenario put in building slots that extension bases now claim must move. Fills to[] with the new slot for each from[]
// (0 when no free slot). taken[] marks slots already used by facilities that stay.
inline unsigned relocate_facilities(const Table &t,const unsigned *from,unsigned n,const bool *taken,unsigned *to) {
    bool used[kBuildingSlots]{};
    for(unsigned s=0;s<kBuildingSlots;++s)used[s]=taken[s] || t.is_base(s);
    unsigned moved=0,next=kFirstExt;
    for(unsigned i=0;i<n;++i) {
        to[i]=from[i];
        if(!t.is_base(from[i]))continue;
        while(next<kBuildingSlots && used[next])++next;
        to[i]=next<kBuildingSlots?next:0;
        if(to[i]){used[to[i]]=true;++moved;}
    }
    return moved;
}

// Scenario-editor record for one extension base (kept in the .s14scn edit list and the .extsave sidecar, never in original files).
// Names and readings are UTF-16 like fixdata (city 8 + 8 units, gate same).
struct Record {
    uint8_t no,kind,state,style;            // number 62..255, Kind City/Gate, province (city only), 3D style index
    uint16_t center;                         // hex id of the centre cell (y*220+x)
    uint8_t adjacent[10];                    // neighbouring base numbers, 0 = none
    uint32_t max_gold,max_food,max_troops;   // city caps (gate 0)
    uint8_t owner;                           // force 0..51
    uint32_t gold,food,troops;               // scenario start values (gate: troops only)
    char16_t name[8],reading[8];
};
constexpr uint32_t kRecordMagic=0x31455842;  // "BXE1"
constexpr std::size_t kRecordBytes=4+2+10+12+1+12+32;
inline void put16(uint8_t *p,uint32_t v){p[0]=uint8_t(v);p[1]=uint8_t(v>>8);}
inline void put32(uint8_t *p,uint32_t v){put16(p,v);put16(p+2,v>>16);}
inline uint32_t get16(const uint8_t *p){return p[0]|uint32_t(p[1])<<8;}
inline uint32_t get32(const uint8_t *p){return get16(p)|get16(p+2)<<16;}
inline void write_record(const Record &r,uint8_t *o) {
    o[0]=r.no;o[1]=r.kind;o[2]=r.state;o[3]=r.style;put16(o+4,r.center);std::memcpy(o+6,r.adjacent,10);
    put32(o+16,r.max_gold);put32(o+20,r.max_food);put32(o+24,r.max_troops);o[28]=r.owner;
    put32(o+29,r.gold);put32(o+33,r.food);put32(o+37,r.troops);
    for(int i=0;i<8;++i){put16(o+41+2*i,r.name[i]);put16(o+57+2*i,r.reading[i]);}
}
inline void read_record(const uint8_t *o,Record &r) {
    r.no=o[0];r.kind=o[1];r.state=o[2];r.style=o[3];r.center=uint16_t(get16(o+4));std::memcpy(r.adjacent,o+6,10);
    r.max_gold=get32(o+16);r.max_food=get32(o+20);r.max_troops=get32(o+24);r.owner=o[28];
    r.gold=get32(o+29);r.food=get32(o+33);r.troops=get32(o+37);
    for(int i=0;i<8;++i){r.name[i]=char16_t(get16(o+41+2*i));r.reading[i]=char16_t(get16(o+57+2*i));}
}
static_assert(kRecordBytes==73,"record size");
// Checks one record against the table it is about to join: number free, kind valid, neighbours are bases or the number itself is being
// added in the same batch (checked by the caller after all adds), centre inside the 220x220 grid, gate caps zero.
enum class RecordError {Ok,Number,Kind,Centre,Owner,GateValues};
inline RecordError check_record(const Record &r) {
    if(r.no<kFirstExt)return RecordError::Number;
    if(r.kind!=City && r.kind!=Gate)return RecordError::Kind;
    if(r.center>=48400)return RecordError::Centre;
    if(r.owner>0x33)return RecordError::Owner;
    if(r.kind==Gate && (r.max_gold||r.max_food||r.gold||r.food))return RecordError::GateValues;
    return RecordError::Ok;
}
}  // namespace base_ext
