// "Is this number a city / a base / a troop" with new bases, 2026-12-18 (baseid-42, docs/BASE_EXT_CREATE.md 10-13). Included by native_base_wide.inl
// inside namespace base_ext_hooks. New gates count up from 62 and new cities down from 127, so no constant in the original's
// compares can tell them apart. The instructions around each compare (base_ext_checks.inl, made by tools/base_ext_sites.py) run in a relay
// instead: the numbers the original knows get its own compare, the ones above ask a table of ours. Every register keeps its value and the flags
// are the ones the compare would leave (below = yes, above = no), so the conditional jump, set or move behind it works as it is.
//  AskCity           number-k <= 33h      in while a new city stands
//  AskBase AskTroop  number-k <= 3Dh, officer place 62..561 = troop 1..500      in while any new base stands
//  AskReport         no question: 342720 fills the report row of a city (27841D0, one row per number, past 51 all share row 0 and so the first
//                    city's answer). A new city gets a row of ours, worked out anew each time.
enum AskKind : unsigned char {AskCity,AskBase,AskTroop,AskReport};
struct CheckSite {unsigned id,at;AskKind ask;unsigned char len,cmp_at,cmp_len,k;bool jumps;const char *bytes,*load;unsigned char load_len;};
static const CheckSite check_sites[]={
#include "base_ext_checks.inl"
};
constexpr unsigned kCheckSites=sizeof(check_sites)/sizeof(check_sites[0]),kCheckAt=4096,kCheckStub=160;
static_assert(kCheckAt+kCheckSites*kCheckStub<=kCode,"the relays of the compares fit the code page");
static int check_handles[kCheckSites];
static Obj check_entry(unsigned i) {return relay+kCheckAt+i*kCheckStub;}
static const unsigned char *ask_table(AskKind k) {return k==AskCity?data->city:k==AskBase?data->known:data->troop;}
static void emit_check(unsigned which) {
    const CheckSite &s=check_sites[which];const Obj from=image+GA(s.id)+s.at;
    const auto byte=[&](unsigned i){return static_cast<unsigned char>(s.bytes[i]);};
    Code c{check_entry(which)};
    if(s.ask==AskReport) {   // rcx = row, rdx = city; rax and the flags are free at a function's entry
        c.put({0x0F,0xB7,0x42,0x4E,0x83,0xE8,62,0x83,0xF8,65,0x77,0});const Obj skip=c.at;                              // movzx eax,word [rdx+4Eh]; sub eax,62; cmp eax,65; ja original
        c.put({0x48,0x8D,0x0C,0x40,0x48,0x8D,0x05});c.rip(data->report[62],0);c.put({0x48,0x8D,0x0C,0xC8});            // lea rcx,[rax+rax*2]; lea rax,[rows]; lea rcx,[rax+rcx*8]
        c.put({0xC7,0x41,0x14,1,0,0,0});skip[-1]=static_cast<unsigned char>(c.at-skip);                                // mov dword [rcx+14h],1: work it out
        for(unsigned i=0;i<s.len;++i)c.put({byte(i)});
        c.jump(from+s.len);return;
    }
    const unsigned tail=s.cmp_at+s.cmp_len;
    for(unsigned i=0;i<tail;++i)c.put({byte(i)});
    // The original's own answer stands: below its bound for a city or base, above it for a troop (a place below 62 wraps around).
    const unsigned char known=s.ask==AskTroop?0x87:s.ask==AskBase && byte(tail-1)==0x3E?0x82:0x86;   // ja / jb / jbe
    c.put({0x0F,known});const Obj keep=c.at;c.u32(0);
    c.put({0x50});for(unsigned i=0;i<s.load_len;++i)c.put({static_cast<unsigned char>(s.load[i])});                   // push rax; rax = the number - k
    c.put({0x48,0x83,0xF8,static_cast<unsigned char>(s.ask==AskTroop?0x41:0x7F-s.k),0x77,0});const Obj out=c.at;       // cmp rax,last; ja out
    c.put({0x51,0x48,0x8D,0x0D});c.rip(ask_table(s.ask)+s.k,0);c.put({0x80,0x3C,0x01,0x01,0x59,0x58,0xEB,0});const Obj done=c.at;   // push rcx; lea rcx,[table+k]; cmp byte [rcx+rax],1; pop rcx; pop rax; jmp end
    out[-1]=static_cast<unsigned char>(c.at-out);
    c.put({0x58});for(unsigned i=s.cmp_at;i<tail;++i)c.put({byte(i)});                                             // pop rax; the compare again
    done[-1]=static_cast<unsigned char>(c.at-done);{const int rel=static_cast<int>(c.at-(keep+4));memcpy(keep,&rel,4);}
    const unsigned jump=!s.jumps?0u:s.len-tail>=6 && byte(s.len-6)==0x0F && (byte(s.len-5)&0xF0)==0x80?6u:2u;
    for(unsigned i=tail;i<s.len-jump;++i)c.put({byte(i)});
    if(jump) {
        int rel=0;if(jump==6)memcpy(&rel,s.bytes+s.len-4,4);else rel=static_cast<signed char>(byte(s.len-1));
        c.put({static_cast<unsigned char>(0x70|((byte(jump==6?s.len-5:s.len-2)&15)^1)),14});c.jump(from+s.len+rel);      // the opposite condition goes over the jump
    }
    c.jump(from+s.len);
}
static void emit_checks() {for(unsigned i=0;i<kCheckSites;++i)emit_check(i);}
static unsigned install_checks() {   // registered and taken out again; the places that went well
    unsigned ok=0;
    for(unsigned i=0;i<kCheckSites;++i) {
        const CheckSite &s=check_sites[i];
        const int h=check_handles[i]=layout->hook_span(BaseWideOwner,GA(s.id)+s.at,reinterpret_cast<const uint8_t *>(s.bytes),s.len,check_entry(i),LAYOUT_ALL_OR_NONE);
        ok+=h>0 && layout->unhook(h)==LAYOUT_UNHOOK_REMOVED;
    }
    return ok;
}
