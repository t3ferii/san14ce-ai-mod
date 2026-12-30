#pragma once
// What the fixtures of the extra traits and the extra tactics share: one relay (extra_traits.h Emit) run by itself in this process. All registers are given, the place it
// goes back to is caught, all registers are looked at. `check` is the fixture's own.
// ---- every relay by itself: all registers given, the place it goes back to caught, all registers looked at
enum {RAX,RCX,RDX,RBX,RSP,RBP,RSI,RDI,R8,R9,R10,R11,R12,R13,R14,R15};
struct Regs {uint64_t r[16];};
static uint8_t *near_code;static Regs *regs_in,*regs_out;static uint64_t *target,*on_stack;static uint8_t *enter_code,*catch_code;   // on_stack: what stands at [rsp+78h] and [rsp+A0h]
static void make_catcher(uint8_t *room) {   // room: 4 KB code, behind it 4 KB data
    regs_in=reinterpret_cast<Regs *>(room+4096);regs_out=regs_in+1;target=reinterpret_cast<uint64_t *>(regs_in+2);on_stack=target+1;
    static uint8_t *at;at=room;
    const auto put=[](std::initializer_list<int> b) {for(int x:b)*at++=static_cast<uint8_t>(x);};
    const auto cell=[&](int op,unsigned reg,const void *to) {   // op reg,[rip+x]
        put({0x48|(reg>7?4:0),op,static_cast<int>(5|(reg&7)<<3)});const int32_t d=static_cast<int32_t>(static_cast<const uint8_t *>(to)-(at+4));memcpy(at,&d,4);at+=4;};
    enter_code=at;put({0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x81,0xEC,0x28,0x02,0,0});
    cell(0x8B,RAX,on_stack);put({0x48,0x89,0x44,0x24,0x78,0x48,0x89,0x84,0x24,0xA0,0,0,0});
    for(unsigned i=0;i<16;++i)if(i!=RSP)cell(0x8B,i,&regs_in->r[i]);
    put({0xFF,0x25});const int32_t d=static_cast<int32_t>(reinterpret_cast<uint8_t *>(target)-(at+4));memcpy(at,&d,4);at+=4;
    catch_code=at;for(unsigned i=0;i<16;++i)cell(0x89,i,&regs_out->r[i]);
    put({0x48,0x81,0xC4,0x28,0x02,0,0,0x41,0x5F,0x41,0x5E,0x41,0x5D,0x41,0x5C,0x5F,0x5E,0x5D,0x5B,0xC3});
}
static uint64_t caught;   // where the relay went back to
static void run_relay(uint64_t relay,std::initializer_list<uint64_t> ends) {
    uint8_t kept[2][32];unsigned k=0;caught=0;
    // each end gets its own mark in front of the catcher: push the end's number cannot be used (registers, stack), so ends are tried one at a time
    for(uint64_t e:ends) {uint8_t *p=reinterpret_cast<uint8_t *>(e);memcpy(kept[k++],p,14);}
    k=0;for(uint64_t e:ends) {
        uint8_t *p=reinterpret_cast<uint8_t *>(e);static uint8_t *stub;stub=near_code+0x7000+64*k;
        // inc qword [mark k]; jmp catcher: the flags are not looked at
        uint64_t *mark=reinterpret_cast<uint64_t *>(near_code+0x9800)+k;*mark=0;
        stub[0]=0x48;stub[1]=0xFF;stub[2]=0x05;int32_t d=static_cast<int32_t>(reinterpret_cast<uint8_t *>(mark)-(stub+7));memcpy(stub+3,&d,4);
        stub[7]=0xE9;d=static_cast<int32_t>(catch_code-(stub+12));memcpy(stub+8,&d,4);
        p[0]=0xE9;d=static_cast<int32_t>(stub-(p+5));memcpy(p+1,&d,4);++k;
    }
    *target=relay;reinterpret_cast<void(*)()>(enter_code)();
    k=0;for(uint64_t e:ends) {if(reinterpret_cast<uint64_t *>(near_code+0x9800)[k]==1)caught=e;memcpy(reinterpret_cast<void *>(e),kept[k++],14);}
}
static void mark_regs() {for(unsigned i=0;i<16;++i)regs_in->r[i]=0x1111111100000000ull*(i&7)+0x40000000u+i*0x10101u;}
// `loose`: registers the original does not need any more there; `r` = the one with the answer
static void expect(const char *what,unsigned at,int r,uint64_t value,uint64_t end,unsigned loose=0) {
    check(caught==end,what,at);
    for(int i=0;i<16;++i) {if(i==RSP || (loose>>i&1))continue;if(i==r) {if(regs_out->r[i]!=value)printf("%s %X: reg %d %llX, wanted %llX\n",what,at,i,regs_out->r[i],value);check(regs_out->r[i]==value,"answer",at);}
        else check(regs_out->r[i]==regs_in->r[i],"another register changed",at);}
}
static uint8_t *near_room(const uint8_t *image,size_t size) {
    for(uintptr_t o=uintptr_t(3)<<24;o<uintptr_t(7)<<28;o+=1u<<16)
        if(void *p=VirtualAlloc(reinterpret_cast<void *>((reinterpret_cast<uintptr_t>(image)+o)&~uintptr_t(0xFFFF)),size,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE))return static_cast<uint8_t *>(p);
    return nullptr;
}
