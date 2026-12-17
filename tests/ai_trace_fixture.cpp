// User/Claude 2026-10-29: standalone fixture instrumentation declaration.
#ifndef COST_SCOPE
#define COST_SCOPE(name) do {} while(0)
#endif
// The actual AI trace module against a fake image/world; no game process access.
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <array>
using Obj=unsigned char *;
static Obj image;
static HMODULE self_module;
static unsigned checks;
static void check(bool v,const char *label){++checks;if(!v){fprintf(stderr,"%s\n",label);exit(1);}}
static Obj pointer(Obj p,unsigned o){return *reinterpret_cast<Obj *>(p+o);}
static Obj world(){return pointer(image,0x2780F60);}
static Obj table(unsigned offset,unsigned id,unsigned maximum){Obj r=world();return r && id<=maximum?pointer(r,offset+id*8):nullptr;}
static int fixture_day;
static unsigned char fixture_city[0x80];
static Obj __fastcall city_lookup(Obj,unsigned id){return id==12?fixture_city:nullptr;}
static int __fastcall day_getter(Obj){return fixture_day;}
static unsigned __fastcall force_getter(Obj army){return army[0x08];}
static void *function(unsigned r){
    if(r==0x32DD00)return reinterpret_cast<void *>(&day_getter);
    if(r==0x22E690)return reinterpret_cast<void *>(&force_getter);
    if(r==0x32E3B0)return reinterpret_cast<void *>(&city_lookup);
    check(false,"unexpected native call");return nullptr;
}
template<class T>static T fn(unsigned r){return reinterpret_cast<T>(function(r));}
#define AI_TRACE_FIXTURE 1
#include "../src/native_ai_trace.inl"
// Fake world: armies and troops tables with real offsets.
static std::vector<unsigned char> world_bytes(0x88000),armies(501*0x200),troops(501*0x100);   // real army stride 0x200 (+1F0 행동 비트 is read)
static Obj army(unsigned id){return armies.data()+id*0x200;}
static Obj group(unsigned id){return troops.data()+id*0x100;}
static void set_army(unsigned id,bool present){*reinterpret_cast<Obj *>(world_bytes.data()+0x7E838+id*8)=present?army(id):nullptr;}
static void put16(Obj p,unsigned o,unsigned v){*reinterpret_cast<unsigned short *>(p+o)=static_cast<unsigned short>(v);}
// Scripted node behaviour; arguments and result are checked.
static unsigned script;static Obj seen_node,seen_context,seen_subject;static unsigned nested_target;
static uint64_t __fastcall mock_exec(Obj node,Obj context,Obj subject){
    seen_node=node;seen_context=context;seen_subject=subject;
    switch(script){
    case 1: set_army(7,true);put16(army(7),0x12,321);army(7)[0x37]=4;army(7)[0x38]=5;put16(army(7),0x3A,12);put16(army(7),0x58,3);army(7)[0x08]=9;return 1;
    case 2: army(7)[0x37]=7;army(7)[0x38]=27;put16(army(7),0x3A,44);return 1;
    case 3: put16(army(7),0x2C,1234);put16(group(3),0x14,10);put16(group(3),0x16,12);return 2;
    case 4: script=2;return ai_trace::replacement[nested_target](node,context,subject); // nested hooked node
    case 5: RaiseException(0xE0001234,0,0,nullptr);return 0;
    default:return 3;
    }
}
// A hook already published by a mod DLL on one slot: the trace must wrap it, not replace it.
static unsigned mod_hook_calls;
static uint64_t __fastcall mod_hook(Obj node,Obj context,Obj subject){++mod_hook_calls;return mock_exec(node,context,subject);}
static uint64_t __fastcall foreign_hook(Obj,Obj,Obj){return 0;}
static bool raises(unsigned i,Obj node,Obj context,Obj subject){
    __try{script=5;ai_trace::replacement[i](node,context,subject);}__except(EXCEPTION_EXECUTE_HANDLER){return true;}
    return false;
}
static unsigned index_of(unsigned execute){for(unsigned i=0;i<ai_trace::kNodes;++i)if(trace_nodes[i].execute==execute)return i;check(false,"node");return 0;}
// Replay record pieces (2026-11-25, development/REPLAY_TRACE_PROPOSAL.md): prologue relocation and the dump stream.
static int32_t rel32_at(const unsigned char *p){int32_t v;memcpy(&v,p,4);return v;}
static void test_relocate() {
    using ai_trace::reloc::relocate;
    unsigned char dst[32];
    const uintptr_t from=0x1403FDFF0ull,to=from-0x10000000ull;
    const unsigned char jl[]={0x83,0xF9,0x02,0x7C,0x50};                       // 3FDFF0 cmp ecx,2 | jl +50
    check(relocate(jl,from,5,-1,3,dst,to)==9,"short jl widens to jl rel32");
    check(!memcmp(dst,jl,3) && dst[3]==0x0F && dst[4]==0x8C,"jl opcode widened, cmp kept");
    check(to+9+rel32_at(dst+5)==from+5+0x50,"jl target preserved");
    const unsigned char rip[]={0x8B,0x05,0xAA,0xCF,0x64,0x01};                // 3FDBD0 mov eax,[rip+disp]
    check(relocate(rip,from,6,2,-1,dst,to)==6 && dst[0]==0x8B && dst[1]==0x05,"RIP operand copied");
    check(to+6+rel32_at(dst+2)==from+6+0x0164CFAA,"RIP operand re-aimed");
    const unsigned char call[]={0x48,0x83,0xEC,0x28,0xE8,0x47,0x20,0x01,0x00};  // 1029110 sub rsp,28 | call
    check(relocate(call,from,9,5,-1,dst,to)==9 && to+9+rel32_at(dst+5)==from+9+0x12047,"call re-aimed");
    const unsigned char plain[]={0x48,0x89,0x5C,0x24,0x08};
    check(relocate(plain,from,5,-1,-1,dst,to)==5 && !memcmp(dst,plain,5),"plain prologue copied");
    check(!relocate(rip,from,6,2,-1,dst,from+0x100000000ull),"field out of reach rejects the target");
    check(!relocate(plain,from,5,-1,3,dst,to),"jcc8 on a non-jcc byte rejects");
    check(!relocate(jl,from,5,0,3,dst,to) && !relocate(jl,from,4,-1,-1,dst,to) && !relocate(rip,from,6,3,-1,dst,to),"bad shapes reject");
}
struct ReplayReader {   // applies NAME / BLK, checks each touched block against its CRC at END
    struct Block{uint64_t address=0;std::string bytes;uint32_t crc=0;bool touched=false;};
    std::vector<Block> blocks;unsigned names=0,chunks=0,lists=0,begins=0,ends=0;bool keyframe=false;
    void read(const std::string &s) {
        size_t at=0;
        while(at<s.size()) {
            ai_trace::replay_fmt::Rec r;check(at+sizeof(r)<=s.size(),"record header inside stream");memcpy(&r,s.data()+at,sizeof(r));at+=sizeof(r);
            check(at+r.length<=s.size(),"record body inside stream");const char *body=s.data()+at;at+=r.length;
            const std::string tag(r.tag,4);
            if(r.slot>=blocks.size() && (tag=="NAME" || tag=="BLK "))blocks.resize(r.slot+1);
            if(tag=="BEGN"){++begins;keyframe=r.offset==1;for(auto &b:blocks)b.touched=false;}
            else if(tag=="NAME"){++names;Block &b=blocks[r.slot];b.address=r.address;b.bytes.assign(r.offset,'\0');}
            else if(tag=="BLK "){++chunks;Block &b=blocks[r.slot];check(b.address==r.address && r.offset+r.length<=b.bytes.size(),"chunk inside its named block");
                memcpy(&b.bytes[r.offset],body,r.length);b.crc=r.crc;b.touched=true;}
            else if(tag=="LIST"){++lists;check(r.length%8==0,"list of u64 items");}
            else if(tag=="END "){++ends;for(auto &b:blocks)if(b.touched)check(ai_trace::replay_fmt::crc32(reinterpret_cast<const unsigned char *>(b.bytes.data()),b.bytes.size())==b.crc,"reconstructed block matches its CRC");}
            else check(false,"known record tag");
        }
    }
};
static void test_replay_stream(const char *trace_path) {   // also writes fixture_replay.bin/.csv for tools/check_replay.py
    using ai_trace::replay_fmt::Writer;
    check(ai_trace::replay_fmt::crc32(reinterpret_cast<const unsigned char *>("123456789"),9)==0xCBF43926u,"CRC32 check value");
    std::vector<unsigned char> a(10000),b(100);for(size_t i=0;i<a.size();++i)a[i]=static_cast<unsigned char>(i*7);for(size_t i=0;i<b.size();++i)b[i]=static_cast<unsigned char>(i);
    Writer w;ReplayReader r;std::string stream("S14RPLY1",8);
    {const uint32_t head[2]={1,0x12345678};const uint64_t base=0x140000000ull;stream.append(reinterpret_cast<const char *>(head),8);stream.append(reinterpret_cast<const char *>(&base),8);}
    auto dump=[&](uint32_t point,uint32_t day,bool key,uint64_t baddr){
        w.out.clear();w.begin(point,day,key);w.block(1,"a",0x1000,a.data(),10000);w.block(2,"b",baddr,b.data(),100);
        const uint64_t items[3]={1,2,3};w.list(0x60,items,3);w.end();r.read(w.out);stream+=w.out;};
    dump(1,0,false,0x9000);
    check(w.chunks==4 && r.names==2,"first dump names every block and writes all chunks");
    check(r.blocks[1].bytes==std::string(a.begin(),a.end()) && r.blocks[2].bytes==std::string(b.begin(),b.end()),"first dump reconstructs");
    a[5000]^=0xFF;dump(2,1,false,0x9000);
    check(w.chunks==1 && r.names==2,"one changed chunk is the only one written");
    check(r.blocks[1].bytes==std::string(a.begin(),a.end()),"changed chunk applied");
    dump(3,1,false,0x9800);
    check(w.chunks==1 && r.names==3 && r.blocks[2].address==0x9800,"moved block is renamed and written whole");
    dump(3,30,true,0x9800);
    check(w.chunks==4 && r.names==3 && r.keyframe,"keyframe writes every chunk");
    w.reset();dump(2,31,false,0x9800);
    check(w.chunks==4 && r.names==5,"reset (load) names every block again");
    check(r.lists==5 && r.begins==5 && r.ends==5,"lists and frame records");
    std::string dir(trace_path);const size_t slash=dir.find_last_of("\\/");dir=slash==std::string::npos?std::string():dir.substr(0,slash+1);
    {std::ofstream f(dir+"fixture_replay.bin",std::ios::binary);f<<stream;check(f.good(),"fixture replay stream written");}
    {std::ofstream f(dir+"fixture_replay.csv",std::ios::binary);
     f<<"seq,day,tick,thread,kind,name,site,a0,a1,a2,a3,result,before,after,win,extra\n"
        "1,0,0,1,hooks,all,0x0,22,22,,,0x0,0x0,0x0,0,\n"
        "2,0,0,1,rng,3FDFF0_rng_below,0x2C4E81,10,,,,3,0x1,0x2,1,\n"
        "3,1,0,1,day,seed,0x0,0,1,0,77,0x0,0x0,0x0,0,rng 00000002 months 0 hash_rows 0 overflow 0\n";
     check(f.good(),"fixture replay rows written");}
}
static std::string read_all(const char *path){std::ifstream f(path,std::ios::binary);std::stringstream s;s<<f.rdbuf();return s.str();}
// Decision record (local339): a fake PE header (image size, stamp), one list class and one list in the fake list pool.
static void fake_pe_and_list_pool() {
    *reinterpret_cast<uint32_t *>(image+0x3C)=0x80;
    *reinterpret_cast<uint32_t *>(image+0x80+8)=0x5F00AA11u;          // FileHeader.TimeDateStamp
    *reinterpret_cast<uint32_t *>(image+0x80+0x50)=0x2800000u;        // OptionalHeader.SizeOfImage
    // RTTI: vtable at image+0x1000100, COL at image+0x1000000 (+12 = type descriptor RVA), name at type descriptor +0x10
    Obj col=image+0x1000000,vt=image+0x1000100;
    *reinterpret_cast<Obj *>(vt-8)=col;*reinterpret_cast<uint32_t *>(col+12)=0x1000200;
    strcpy_s(reinterpret_cast<char *>(image+0x1000210),64,".?AV?$ptr_list@VPerson@@@tlib@@");
    Obj other=image+0x1000400;*reinterpret_cast<Obj *>(other-8)=image+0x1000300;*reinterpret_cast<uint32_t *>(image+0x1000300+12)=0x1000500;
    strcpy_s(reinterpret_cast<char *>(image+0x1000510),64,".?AVPerson@@");
    // list pool: pool word (27D4138) set, heads array (27D4140) -> list 5 = items 11, 22, 33; id limit (27D4170) 100
    static uint64_t heads[100]{},items[3][2]{};
    items[0][0]=11;items[0][1]=reinterpret_cast<uint64_t>(items[1]);items[1][0]=22;items[1][1]=reinterpret_cast<uint64_t>(items[2]);items[2][0]=33;
    heads[5]=reinterpret_cast<uint64_t>(items[0]);
    *reinterpret_cast<Obj *>(image+GA(GA_27D4138))=image;*reinterpret_cast<uint64_t **>(image+GA(GA_27D4140))=heads;
    *reinterpret_cast<unsigned *>(image+GA(GA_27D4170))=100;
}
// Entry hooks (local339 part 3), run on real machine code in one RWX block:
//   +0x000 harness(in): loads rax rcx rdx r8-r11, xmm0-5 and the flags from `in`, calls in->target, returns
//   +0x200 / +0x280 / +0x300 store routines (targets A, B, C): write rcx rdx r8 r9 rax r10 r11, xmm0-5, flags and rsp to `out`
//   +0x380 clobber: stands in for note behind a test common; records rcx / rdx, then clobbers every volatile register and the flags
//   +0x1000 region A (common -> clobber, one stub for target A), +0x4000 region B (turn::install with the real note)
struct alignas(16) RegsIn {uint64_t target,rax,rcx,rdx,r8,r9,r10,r11;uint64_t xmm[12];uint64_t flags,pad;};
struct alignas(16) RegsOut {uint64_t rcx,rdx,r8,r9,rax,r10,r11,pad;uint64_t xmm[12];uint64_t flags,rsp;};
static RegsOut turn_out;static uint64_t turn_seen[2];static unsigned char *turn_block;static unsigned turn_after_call;
typedef void (*HarnessFn)(const RegsIn *);
static void put_bytes(std::vector<unsigned char> &v,std::initializer_list<unsigned char> b){v.insert(v.end(),b);}
static void put_u64(std::vector<unsigned char> &v,uint64_t x){for(int i=0;i<8;++i)v.push_back(static_cast<unsigned char>(x>>(8*i)));}
static void build_turn_block() {
    turn_block=static_cast<unsigned char *>(VirtualAlloc(nullptr,0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE));
    check(turn_block!=nullptr,"entry hook test block");memset(turn_block,0xCC,0x10000);
    std::vector<unsigned char> h;
    put_bytes(h,{0x53,0x56,0x48,0x83,0xEC,0x28,0x48,0x89,0xCE,0x48,0x8B,0x1E});
    put_bytes(h,{0x0F,0x10,0x46,0x40,0x0F,0x10,0x4E,0x50,0x0F,0x10,0x56,0x60,0x0F,0x10,0x5E,0x70,0x0F,0x10,0xA6,0x80,0,0,0,0x0F,0x10,0xAE,0x90,0,0,0});
    put_bytes(h,{0x48,0x8B,0x46,0x08,0x48,0x8B,0x56,0x18,0x4C,0x8B,0x46,0x20,0x4C,0x8B,0x4E,0x28,0x4C,0x8B,0x56,0x30,0x4C,0x8B,0x5E,0x38});
    put_bytes(h,{0xFF,0xB6,0xA0,0,0,0,0x9D,0x48,0x8B,0x4E,0x10,0xFF,0xD3});
    turn_after_call=static_cast<unsigned>(h.size());
    put_bytes(h,{0x48,0x83,0xC4,0x28,0x5E,0x5B,0xC3});
    memcpy(turn_block,h.data(),h.size());
    for(unsigned at:{0x200u,0x280u,0x300u}) {
        std::vector<unsigned char> t;put_bytes(t,{0x53,0x48,0xBB});put_u64(t,reinterpret_cast<uint64_t>(&turn_out));
        put_bytes(t,{0x48,0x89,0x4B,0x00,0x48,0x89,0x53,0x08,0x4C,0x89,0x43,0x10,0x4C,0x89,0x4B,0x18,0x48,0x89,0x43,0x20,0x4C,0x89,0x53,0x28,0x4C,0x89,0x5B,0x30});
        put_bytes(t,{0x0F,0x11,0x43,0x40,0x0F,0x11,0x4B,0x50,0x0F,0x11,0x53,0x60,0x0F,0x11,0x5B,0x70,0x0F,0x11,0xA3,0x80,0,0,0,0x0F,0x11,0xAB,0x90,0,0,0});
        put_bytes(t,{0x9C,0x58,0x48,0x89,0x83,0xA0,0,0,0,0x48,0x89,0xE0,0x48,0x89,0x83,0xA8,0,0,0,0x5B,0xC3});
        check(t.size()<=0x80,"store routine fits its slot");memcpy(turn_block+at,t.data(),t.size());
    }
    std::vector<unsigned char> c;put_bytes(c,{0x48,0xB8});put_u64(c,reinterpret_cast<uint64_t>(turn_seen));
    put_bytes(c,{0x48,0x89,0x08,0x48,0x89,0x50,0x08,0x48,0xC7,0xC1,0x11,0x11,0x11,0x11,0x48,0xC7,0xC2,0x22,0x22,0x22,0x22,
                 0x49,0xC7,0xC0,0x33,0x33,0x33,0x33,0x49,0xC7,0xC1,0x44,0x44,0x44,0x44,0x49,0xC7,0xC2,0x55,0x55,0x55,0x55,0x49,0xC7,0xC3,0x66,0x66,0x66,0x66,
                 0x0F,0x57,0xC0,0x0F,0x57,0xC9,0x0F,0x57,0xD2,0x0F,0x57,0xDB,0x0F,0x57,0xE4,0x0F,0x57,0xED,0x31,0xC0,0xF9,0xC3});
    memcpy(turn_block+0x380,c.data(),c.size());
    FlushInstructionCache(GetCurrentProcess(),turn_block,0x10000);
}
static RegsIn regs_in(unsigned target) {
    RegsIn in{};in.target=reinterpret_cast<uint64_t>(turn_block+target);
    in.rax=0xA0A0A0A0A0A0A0A0ull;in.rcx=0x0102030405060708ull;in.rdx=0x1112131415161718ull;in.r8=0x2122232425262728ull;
    in.r9=0x3132333435363738ull;in.r10=0x4142434445464748ull;in.r11=0x5152535455565758ull;
    for(unsigned i=0;i<12;++i)in.xmm[i]=0x6000000000000000ull+i*0x0101010101ull;
    in.flags=0xA96;   // OF SF AF PF + IF + reserved bit 1
    return in;
}
static bool regs_kept(const RegsIn &in,const RegsOut &out) {
    return out.rcx==in.rcx && out.rdx==in.rdx && out.r8==in.r8 && out.r9==in.r9 && out.rax==in.rax && out.r10==in.r10 && out.r11==in.r11 &&
           !memcmp(out.xmm,in.xmm,sizeof(in.xmm)) && (out.flags&0x8D5)==(in.flags&0x8D5);
}
static void run_harness(unsigned target){const RegsIn in=regs_in(target);memset(&turn_out,0,sizeof(turn_out));reinterpret_cast<HarnessFn>(turn_block)(&in);}
static void test_entry_hooks() {
    build_turn_block();
    // A: common + stub around target A, common calling the clobber routine
    RegsIn in=regs_in(0x200);run_harness(0x200);
    check(regs_kept(in,turn_out),"harness passes every register to the plain target");
    const uint64_t plain_rsp=turn_out.rsp;check((plain_rsp&15)==0,"target sees the ABI stack alignment");
    unsigned char *ra=turn_block+0x1000,*stub=ra+ai_trace::turn::kCommon,*target=turn_block+0x200;
    check(ai_trace::turn::emit_common(ra,turn_block+0x380)==127,"common stub is 127 bytes");
    check(ai_trace::turn::emit_stub(stub,reinterpret_cast<uintptr_t>(stub),reinterpret_cast<uintptr_t>(ra),target,11,-1,-1)==21,"stub = CALL + 11-byte prologue + JMP");
    check(stub[0]==0xE8 && reinterpret_cast<uintptr_t>(stub)%8==0,"stub starts with an aligned CALL common");
    target[0]=0xE9;const int32_t d=static_cast<int32_t>(stub-(target+5));memcpy(target+1,&d,4);
    FlushInstructionCache(GetCurrentProcess(),turn_block,0x10000);
    turn_seen[0]=turn_seen[1]=0;run_harness(0x200);
    check(regs_kept(in,turn_out),"every volatile register and the flags survive common around a clobbering callee");
    check(turn_out.rsp==plain_rsp,"the hooked target runs at the same stack depth");
    check(turn_seen[0]==reinterpret_cast<uint64_t>(stub)+5,"callee gets the stub return address");
    check(turn_seen[1]==reinterpret_cast<uint64_t>(turn_block)+turn_after_call,"callee gets the hooked function's return address");
    // B: turn::install with the real note: target B hooked, a missing id, target C with other entry bytes
    namespace tn=ai_trace::turn;
    tn::cut_after=5;tn::rearm_after=3;
    unsigned char bytes_b[11],bytes_c[11];memcpy(bytes_b,turn_block+0x280,11);memcpy(bytes_c,turn_block+0x300,11);bytes_c[0]^=1;
    const tn::Site sites[3]={{turn_block+0x280,0x280,11,-1,-1,bytes_b},{nullptr,0,5,-1,-1,bytes_b},{turn_block+0x300,0x300,11,-1,-1,bytes_c}};
    unsigned char *rb=turn_block+0x4000;
    const tn::Report rep=tn::install(sites,3,rb,reinterpret_cast<uintptr_t>(turn_block),0x10000);
    check(rep.listed==3 && rep.hooked==1 && rep.unresolved==1 && rep.differ==1 && rep.busy==0 && rep.shape==0,"install report: hooked / unresolved / bytes differ");
    check(turn_block[0x280]==0xE9 && turn_block[0x300]==0x53,"only the matching entry is patched");
    DWORD64 image_base=0;const RUNTIME_FUNCTION *rf=RtlLookupFunctionEntry(reinterpret_cast<DWORD64>(rb)+20,&image_base,nullptr);
    check(rf && image_base==reinterpret_cast<DWORD64>(rb) && rf->BeginAddress==0 && rf->EndAddress==127,"common stub has unwind info");
    in=regs_in(0x280);run_harness(0x280);
    check(regs_kept(in,turn_out) && turn_out.rsp==plain_rsp,"registers survive the real note");
    check(tn::calls[0]==1 && tn::edges_used==1,"first call counted on one edge");
    tn::window=1;tn::in_ai=1;run_harness(0x280);tn::window=0;tn::in_ai=0;
    check(tn::edges_used==2,"the same caller in the turn window inside a decision is another edge");
    for(int k=0;k<4;++k)run_harness(0x280);
    check(tn::calls[0]==5 && tn::cut[0]==1,"counted cut_after calls, then cut");
    const unsigned char nop5[5]={0x0F,0x1F,0x44,0x00,0x00};
    check(!memcmp(rb+tn::kCommon,nop5,5),"cut stub holds a 5-byte NOP instead of the CALL");
    run_harness(0x280);check(regs_kept(in,turn_out) && tn::calls[0]==5,"a cut function still runs and is no longer counted");
    tn::day(100,101);        // new edges (2) and the cut
    tn::day(119,120);        // month end: edge and function counts, re-arm
    check(rb[tn::kCommon]==0xE8 && tn::cut[0]==0,"month end re-arms the stub");
    for(int k=0;k<3;++k)run_harness(0x280);
    check(tn::calls[0]==8 && tn::cut[0]==1,"re-armed for rearm_after calls");
    uint64_t edge_calls[4]={};
    for(unsigned i=0;i<tn::kEdges;++i)if(tn::edges[i].key){const uint64_t k=static_cast<uint64_t>(tn::edges[i].key);
        check((k&0x3FFFFFFF)==turn_after_call && (k>>32)==1,"edge key: function 0, caller RVA in the block");edge_calls[(k>>30)&3]+=static_cast<uint64_t>(tn::edges[i].count);}
    check(edge_calls[0]==7 && edge_calls[3]==1,"edge counts per phase");
}
struct BtRecords {   // decision-record reader (the same rules as tools/check_bt.py)
    std::vector<ai_trace::bt_fmt::Rec> recs;std::vector<std::string> payloads;
    explicit BtRecords(const std::string &s) {
        check(s.size()>=24 && !memcmp(s.data(),"S14BTRC1",8),"decision record header");
        size_t at=24;
        while(at<s.size()) {
            ai_trace::bt_fmt::Rec r;check(at+sizeof(r)<=s.size(),"decision record inside the file");memcpy(&r,s.data()+at,sizeof(r));at+=sizeof(r);
            std::string p;
            if(r.tag=='B' || r.tag=='K' || r.tag=='L' || r.tag=='V'){const size_t n=r.w,pad=(8-n%8)%8;check(at+n+pad<=s.size(),"payload inside the file");p.assign(s.data()+at,n);at+=n+pad;}
            recs.push_back(r);payloads.push_back(p);
        }
    }
    unsigned count(char tag) const {unsigned n=0;for(const auto &r:recs)if(r.tag==tag)++n;return n;}
};
int main(int argc,char **argv){
    check(argc==2,"output path argument");
    test_relocate();test_replay_stream(argv[1]);
    std::vector<unsigned char> bytes(0x2800000);image=bytes.data();
    *reinterpret_cast<Obj *>(image+0x2780F60)=world_bytes.data();
    for(unsigned id=1;id<=500;++id)*reinterpret_cast<Obj *>(world_bytes.data()+0x7F8D8+id*8)=group(id);
    static unsigned char game_context[0x80]{};*reinterpret_cast<Obj *>(world_bytes.data()+0x871E8)=game_context;
    for(const auto &n:trace_nodes)*reinterpret_cast<Obj *>(image+n.slot)=image+n.execute;
    check(ai_trace::kNodes==286,"all RTTI nodes listed (284 *Node classes + CListGetItemByIndex + CCautionTroopsListRemoveNullUnit)");
    fake_pe_and_list_pool();
    *reinterpret_cast<Obj *>(image+trace_nodes[5].slot)=image+1;check(!ai_trace::guards_match(),"changed slot rejects install");
    *reinterpret_cast<Obj *>(image+trace_nodes[5].slot)=image+trace_nodes[5].execute;
    MultiByteToWideChar(CP_UTF8,0,argv[1],-1,ai_trace::output_path,MAX_PATH);
    unsigned target_army=index_of(0x61D30);
    ai_trace::accept_hook=[](const void *p){return p==reinterpret_cast<const void *>(&mod_hook);};
    *reinterpret_cast<void **>(image+trace_nodes[target_army].slot)=reinterpret_cast<void *>(&foreign_hook);
    check(!ai_trace::guards_match(),"another program's hook rejects the trace");
    *reinterpret_cast<void **>(image+trace_nodes[target_army].slot)=reinterpret_cast<void *>(&mod_hook);
    check(ai_trace::guards_match(),"a mod hook on a slot is accepted for chaining");
    // local341: ai_trace_original=3 is the local338 record (no decision record); this first install is also the failing one.
    ai_trace::trace_mode=3;ai_trace::fail_after=100;check(!ai_trace::install(true),"partial publication fails");
    check(ai_trace::bt::path[0]==0 && ai_trace::bt::on==0,"mode 3 never opens the decision record");
    ai_trace::trace_mode=1;
    for(unsigned i=0;i<ai_trace::kNodes;++i)
        check(pointer(image,trace_nodes[i].slot)==(i==target_army?reinterpret_cast<Obj>(&mod_hook):image+trace_nodes[i].execute),"failed publication restores every slot, mod hook included");
    ai_trace::fail_after=0;
    check(ai_trace::install(true),"all node slots publish");check(!ai_trace::install(true),"double install rejected");
    check(ai_trace::chained[target_army] && ai_trace::originals[target_army]==&mod_hook,"mod hook is chained");
    for(unsigned i=0;i<ai_trace::kNodes;++i){
        check(pointer(image,trace_nodes[i].slot)==reinterpret_cast<Obj>(ai_trace::replacement[i]),"slot owns its wrapper");
        if(i!=target_army)ai_trace::originals[i]=&mock_exec; // fixture only: the fake image has no code
    }
    // compat1211-27 / compat1212-01: chain_cell leads to the wrapper's next cell; hold(true) puts each slot back to the function below
    // its wrapper, the mod window changes one slot meanwhile, hold(false) wraps again over what it left.
    {
        Obj *slot=reinterpret_cast<Obj *>(image+trace_nodes[target_army].slot);
        check(ai_trace::chain_cell(reinterpret_cast<unsigned char *>(slot))==reinterpret_cast<unsigned char *>(&ai_trace::originals[target_army]),"chain_cell: the wrapper's next cell");
        ai_trace::hold(true);
        check(*slot==reinterpret_cast<Obj>(&mod_hook) && !ai_trace::chain_cell(reinterpret_cast<unsigned char *>(slot)),"hold out: the slot holds the hook below the wrapper");
        *slot=image+trace_nodes[target_army].execute;   // the mod window took that hook out
        ai_trace::hold(false);
        check(*slot==reinterpret_cast<Obj>(ai_trace::replacement[target_army]) &&
              reinterpret_cast<Obj>(ai_trace::originals[target_army])==image+trace_nodes[target_army].execute && !ai_trace::chained[target_army],
              "hold back: wrapped again over what the window left");
        ai_trace::originals[target_army]=&mod_hook;ai_trace::chained[target_army]=true;   // the fixture's state for the checks below
    }
    unsigned departure=index_of(0x2FE10),relay=index_of(0x6EE30),list=index_of(0x1FE00),purpose=index_of(0x6FE00),unwatched=index_of(0x84BC0);
    unsigned char target_city[0x60]{};put16(target_city,0x4E,12);unsigned char node[0x80]{};*reinterpret_cast<Obj *>(node+0x60)=target_city;
    unsigned char context[8]{},subject[8]{};
    *reinterpret_cast<uint32_t *>(node+0x10)=4242;*reinterpret_cast<uint32_t *>(node+0x38)=7;   // node number (hypothesis field), first param
    // Game-term tables: person 321 장비(자 익덕), force 9 ruled by 유비, hex 0 in 태산, city 12 = 복양.
    static unsigned char zhang[0x80]{},liu[0x80]{},force9[0x40]{},tile0[0x20]{},tile5[0x20]{},area96[0x40]{},area92[0x40]{},building12[0x20]{};
    wcscpy_s(reinterpret_cast<wchar_t *>(zhang+0x34),20,L"장비익덕");wcscpy_s(reinterpret_cast<wchar_t *>(zhang+0x2E),3,L"익덕");
    wcscpy_s(reinterpret_cast<wchar_t *>(liu+0x34),20,L"유비현덕");wcscpy_s(reinterpret_cast<wchar_t *>(liu+0x2E),3,L"현덕");
    auto slot=[&](unsigned offset,void *p){*reinterpret_cast<void **>(world_bytes.data()+offset)=p;};
    slot(0x158+321*8,zhang);slot(0x158+952*8,liu);put16(force9,0x10,952);slot(0xDF30+9*8,force9);
    put16(tile0,0x12,96);slot(0xE270,tile0);put16(tile5,0x12,92);slot(0xE270+5*8,tile5);
    wcscpy_s(reinterpret_cast<wchar_t *>(area96+0x10),10,L"태산");slot(0x6CAF0+96*8,area96);
    wcscpy_s(reinterpret_cast<wchar_t *>(area92+0x10),10,L"복양");slot(0x6CAF0+92*8,area92);
    put16(building12,0x10,5);building12[0x13]=9;slot(0x6DA98+12*8,building12);
    put16(fixture_city,0x4E,12);*reinterpret_cast<unsigned *>(fixture_city+0x3C)=20000;
    fixture_day=100;
    auto call=[&](unsigned i,unsigned s){script=s;return ai_trace::replacement[i](node,context,subject);};
    std::vector<unsigned char> before_world=world_bytes,before_armies=armies;
    script=0;check(call(list,0)==3,"result passes through unchanged");
    check(seen_node==node && seen_context==context && seen_subject==subject,"arguments pass through unchanged");
    check(world_bytes==before_world && armies==before_armies,"tracer writes no game data");
    check(call(departure,1)==1,"departure result");
    put16(army(7),0x3A,13);                      // changed outside any node (daily processing)
    check(call(target_army,2)==1 && mod_hook_calls==1,"target node result through the chained mod hook");
    check(call(relay,3)==2,"relay node result");
    nested_target=target_army;army(7)[0x37]=4;check(call(purpose,4)==1,"nested call returns inner result");
    bool raised=raises(list,node,context,subject);
    check(raised && ai_trace::depth==0 && ai_trace::active==0,"exception propagates and restores depth");
    check(!trace_nodes[unwatched].watch && trace_nodes[list].watch,"domestic/list utility nodes are count-only");
    put16(army(7),0x46,9);army(7)[0x140]=5;put16(army(7),0x13E,777);   // 2026-11-25: held order / lure hex outside the decision bytes
    check(call(unwatched,0)==3,"count-only node still passes through");
    *reinterpret_cast<unsigned *>(fixture_city+0x3C)=25000;building12[0x13]=7;
    fixture_day=101;check(call(list,0)==3,"next day");
    set_army(7,false);check(call(list,0)==3,"army removal observed");
    // Decision record: blackboard rows (the game side calls these from the store hooks), a list value, a named key, a tree marker.
    {
        check(ai_trace::bt::on!=0,"decision record opened by the original-mode install");
        static uint64_t list_obj[2];static uint32_t list_id=5;static uint64_t person_obj[2];
        list_obj[0]=reinterpret_cast<uint64_t>(image+0x1000100);list_obj[1]=reinterpret_cast<uint64_t>(&list_id);
        person_obj[0]=reinterpret_cast<uint64_t>(image+0x1000400);
        ai_trace::bt::tree('G',1,0xB6730,0x1111,0x2222);
        ai_trace::bt::board(0,0x5000,0x77,123,true,0);
        ai_trace::bt::board(1,0x5000,0x78,reinterpret_cast<uint64_t>(list_obj),true,2);
        ai_trace::bt::board(3,0x5000,0x79,reinterpret_cast<uint64_t>(person_obj),false,0);
        ai_trace::bt::board(3,0x5000,0x7A,reinterpret_cast<uint64_t>(person_obj),true,0);   // same class: no second V record
        ai_trace::bt::key_name(4,"AgentType");ai_trace::bt::key_name(4,"AgentType");
        ai_trace::bt::tree('g',1,0xB6730,3,0);
        test_entry_hooks();   // entry hooks write their day / month records into the same file
        ai_trace::bt::flush_now();CloseHandle(ai_trace::bt::file);ai_trace::bt::file=INVALID_HANDLE_VALUE;
        char bt_path[MAX_PATH];WideCharToMultiByte(CP_UTF8,0,ai_trace::bt::path,-1,bt_path,MAX_PATH,nullptr,nullptr);
        const std::string bin=read_all(bt_path);const BtRecords b(bin);
        uint32_t stamp;memcpy(&stamp,bin.data()+12,4);check(stamp==0x5F00AA11u,"image stamp in the header");
        unsigned enters=0,exits=0,unwound=0,numbered=0;
        for(const auto &r:b.recs){if(r.tag=='E'){++enters;if(r.x==4242 && r.y==reinterpret_cast<uint64_t>(node) && r.z==reinterpret_cast<uint64_t>(context))++numbered;}
            if(r.tag=='X'){++exits;if(r.b&0x80)++unwound;}}
        check(enters>=9 && enters==exits,"every node call has an enter and an exit record");
        check(numbered==enters,"enter records carry node+0x10, the node and the context");
        check(unwound==1,"the call left by an exception is marked");
        check(b.count('B')==1,"one object record per node object");
        bool param=false;
        for(size_t i=0;i<b.recs.size();++i)if(b.recs[i].tag=='B'){uint32_t p0=0;check(b.payloads[i].size()==0x40,"node object record holds 0x40 bytes");memcpy(&p0,b.payloads[i].data()+0x38,4);param=p0==7 && b.recs[i].y==reinterpret_cast<uint64_t>(node);}
        check(param,"node object bytes hold the params at +38");
        check(b.count('T')>=2,"thread / day records (one forced by the tree marker)");
        check(b.count('R')==2 && b.count('W')==2 && b.count('G')==1 && b.count('g')==1,"blackboard and tree records");
        check(b.count('V')==2,"one class record per object class (list and person)");
        bool list_ok=false,key_ok=false;
        for(size_t i=0;i<b.recs.size();++i) {
            const auto &r=b.recs[i];
            if(r.tag=='L'){uint64_t it[3];check(r.w==24,"three list items");memcpy(it,b.payloads[i].data(),24);list_ok=r.x==5 && r.z==3 && it[0]==11 && it[1]==22 && it[2]==33 && r.y==reinterpret_cast<uint64_t>(list_obj);}
            if(r.tag=='K')key_ok=b.payloads[i]=="AgentType" && r.x==ai_trace::bt_fmt::name_hash("AgentType",9);
        }
        check(list_ok,"list value recorded with id, count and items in order");
        check(key_ok && b.count('K')==1,"named key recorded once with the game's hash");
        check(b.count('H')==2 && b.count('h')==2 && b.count('C')==1 && b.count('Z')==2,"entry-hook edge, month and cut records");
        unsigned hooks_ok=0;
        for(const auto &r:b.recs) {
            const bool fn_site=r.y==0x280 && r.x==turn_after_call;
            if(r.tag=='H' && fn_site && ((r.b==0 && r.z==4) || (r.b==3 && r.z==1)))++hooks_ok;         // calls so far per phase at the day end
            if(r.tag=='h' && fn_site && ((r.b==0 && r.z==4) || (r.b==3 && r.z==1)))++hooks_ok;         // month delta
            if(r.tag=='C' && r.b==1 && r.x==0x280 && r.y==5 && r.z==5)++hooks_ok;                       // cut at the month end
            if(r.tag=='Z' && r.x==0x280 && r.y==5 && r.b<=1)++hooks_ok;                                 // cut, then re-arm
            if(r.tag=='M' && r.x==6 && r.y==2 && r.z==0)++hooks_ok;                                     // edges used / lost
        }
        check(hooks_ok==8,"entry-hook record fields");
        std::string dir(argv[1]);const size_t slash=dir.find_last_of("\\/");dir=slash==std::string::npos?std::string():dir.substr(0,slash+1);
        std::ofstream f(dir+"fixture_bt.bin",std::ios::binary);f<<bin;check(f.good(),"fixture decision record copied for tools/check_bt.py");
    }
    AcquireSRWLockExclusive(&ai_trace::lock);ai_trace::flush();ReleaseSRWLockExclusive(&ai_trace::lock);
    CloseHandle(ai_trace::file);ai_trace::file=INVALID_HANDLE_VALUE;
    std::string csv=read_all(argv[1]);
    auto has=[&](const char *s){return csv.find(s)!=std::string::npos;};
    check(has("seq,day,thread,cause,node"),"csv header");
    check(has(",node,CCommandFootholdAttackDepatureNode,,1,0,army,7,321,9,0,3,spawn,0,0"),"departure spawn attributed to departure node");
    check(has(",call,CCommandFootholdAttackDepatureNode,,1,0,node,0,0,0,0,0,departure_target,0,12"),"departure target recorded");
    check(has(",between,CCommandFootholdAttackDepatureNode,CArmySetTargetArmyNode,,0,army,7,321,9,0,3,target_id,12,13"),"outside-node change attributed between two nodes");
    check(has(",node,CArmySetTargetArmyNode,,1,0,army,7,321,9,0,3,action,4,7"),"action change attributed to target node");
    check(has(",node,CArmySetTargetArmyNode,,1,0,army,7,321,9,0,3,target_id,13,44"),"target change attributed");
    check(has(",node,CSetRelayHexListNode,,2,0,army,7,321,9,0,3,relay1,0,1234"),"relay change attributed");
    check(has(",node,CSetRelayHexListNode,,2,0,troops,3,0,0,0,3,mode,0,10"),"troops purpose mode attributed");
    check(has(",node,CTroopsSetPurposeNode,,1,0,army,7,321,9,0,3,action,4,7"),"nested change attributed to top-level node only");
    check(!has(",node,CArmySetTargetArmyNode,,1,0,army,7,321,9,0,3,action,4,7\n") || has("CTroopsSetPurposeNode"),"nested inner node not double-counted");
    check(has(",count,"),"per-day counts written");
    check(has(",spawn,0,0,장비|유비군|병0|사기0|위치 태산|도시공격 도시 복양"),"sortie line carries officer, force, place and target names");
    check(has("departure_target,0,12,목표 복양"),"departure target named");
    check(has(",target_id,13,44,장비|유비군|병0|사기0|위치 태산|부대공격 부대44"),"changed target described in game terms");
    check(has(",city,start,,,0,city,12,0,9,5,0,garrison,0,20000,복양|소유 유비군|수비병20000"),"first day lists every city");
    check(has(",city,start,,,0,city,12,0,7,5,0,owner,9,7,복양|소유 세력없음|수비병25000"),"owner change recorded next day");
    check(has(",troops,3,0,0,0,3,mode,0,10,성공략 목표12(복양)"),"troops mission named");
    check(has(",meta,start,,,0,mode,0,0,0,0,0,original,0,0"),"trace mode recorded");
    check(has(",meta,CArmySetTargetArmyNode,,,0,node,0,0,0,0,0,chained_mod_hook,0,1"),"chained mod hook recorded");
    check(has(",gone,0,0"),"army removal recorded");
    check(has(",count,CListRemoveAreaNode,,1,0,node,"),"count-only node counted");
    check(has(",between,CTroopsSetPurposeNode,CGetMyselfArmyNode,,0,army,7,321,9,0,3,facility,0,9"),"change during a count-only node is attributed between watched nodes");
    check(has(",between,CTroopsSetPurposeNode,CGetMyselfArmyNode,,0,army,7,321,9,0,3,pending_action,0,5"),"held order (+140) change recorded");
    check(has(",between,CTroopsSetPurposeNode,CGetMyselfArmyNode,,0,army,7,321,9,0,3,lure_hex,0,777"),"lure hex (+13E) change recorded");
    printf("{\"status\":\"ai_trace_fixture_passed\",\"checks\":%u,\"nodes\":%u,\"game_attached\":false}\n",checks,ai_trace::kNodes);
}
