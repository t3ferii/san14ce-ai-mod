// Room for 1000 officers of the player's own, 2026-12-24 (new1224-1, docs/SCENARIO_SHARE_DESIGN.md 3-4). Included by scenario_editor_dll.cpp after
// native_base_create.inl. Where the original holds its 150 was found by 석군 (seokgoon, 삼국지 도원결의 카페, 「신무장 1000칸 확장 패치」); this is a
// new design on that list: hooks of the Layout manager, no written-over constants.
//  officers    A second, longer table of all officers stands behind the longer world (kOfficerRoomAt, 2701 entries). The original's own table keeps
//              its 1851 entries, so everything that reads entry 0 (1845 places) stays as it is. Numbers 3001..3150 keep their entries
//              1401..1550; 3151..4000 are entries 1851..2700.
//  own list    The list of the officers the player made (208DD0): 1000 entries behind the original's manager (+B5180h). The first 150 records are in
//              both lists.
//  switch      None of its own (user 2026-12-24): it comes with the scenario editor, [scenario_editor] enabled. Off = the original's 150.
//  places      officer_room_sites.inl: each runs a few instructions in a relay instead. In from the moment the longer world block exists; all or
//              none. Never taken out again: the tables live as long as the game does.
//  61A700      keeps a copy of every record on its stack (150): the array is a buffer of ours.
//  save        says 1851 entries while nobody stands in the ones behind, so such a save opens in the original too; 2701 otherwise.
//  own file    The game's file of the officers the player made keeps its 150 records. The rest is a file of ours. A longer file (his patch, 1000
//              records of 1117 or 1121 bytes) is taken over when the game reads it.
namespace officer_room {
constexpr const char *RoomOwner="scenario_editor_officer_room";
constexpr unsigned kOld=150,kNew=1000,kSlots=base_ext_hooks::kOfficerSlots,kOldSlots=1851,kTable=base_ext_hooks::kOfficerRoomAt,kManager=0xB5158,kManagerNew=0xB70C0,
    kList=0xB5180,kRecord=0x4A0,kCodeSize=64*1024;
struct Span {unsigned id,at;unsigned char len,code_len;const char *before,*code;};
static const Span spans[]={
#include "officer_room_sites.inl"
};
struct Ask {unsigned id,at,target;unsigned char len;const char *code;};
static const Ask asks[]={       // lea r,[rax+8]; call 208DD0: the call moves r on to the longer list
#include "officer_room_asks.inl"
};
constexpr unsigned kSpans=sizeof(spans)/sizeof(spans[0]),kAsks=sizeof(asks)/sizeof(asks[0]),kOwnSpans=3,kCalls=11,kHooks=kSpans+kAsks+kOwnSpans+kCalls;
static int handles[kHooks];
static unsigned listed;
static Obj relays,at_now;                    // code
static volatile unsigned *save_slots;        // data behind it: the number of entries the next save says
static Obj buffer;                           // 61A700's array
static bool on;
using Code=base_ext_hooks::Code;
static Obj begin() {at_now=relays+((static_cast<size_t>(at_now-relays)+15)&~size_t(15));return at_now;}
static Obj &record(Obj manager,unsigned i) {return *reinterpret_cast<Obj *>(manager+kList+static_cast<size_t>(i)*8);}
static bool stands(Obj officer) {return officer && (sedit::person_number(officer) || fn<int(__fastcall *)(Obj)>(GA_331780)(officer));}
// ---- the calls
using AllocFn=Obj(__fastcall *)(size_t);using EachFn=void(__fastcall *)(Obj,size_t,size_t,void *);using MakeFn=void(__fastcall *)(Obj,size_t,size_t,void *,void *);
using TableFn=void(__fastcall *)(Obj,Obj,Obj *);using LoadFn=int(__fastcall *)(Obj);using CloseFn=void(__fastcall *)(Obj);using ReadFn=int(__fastcall *)(Obj,Obj);
static AllocFn next_manager;static MakeFn next_make;static EachFn next_unmake[2];static TableFn next_save,next_load;
static LoadFn next_list_load[2];static CloseFn next_close_read,next_close_write;static ReadFn next_record;
static Obj __fastcall hook_manager(size_t bytes) {
    if(bytes!=kManager)return next_manager(bytes);
    const Obj p=next_manager(kManagerNew);if(p)memset(p+kManager,0,kManagerNew-kManager);
    return p;
}
static void __fastcall hook_make(Obj,size_t size,size_t,void *make,void *unmake) {next_make(buffer,size,kNew,make,unmake);}
template<unsigned N> static void __fastcall hook_unmake(Obj,size_t size,size_t,void *unmake) {next_unmake[N](buffer,size,kNew,unmake);}
static void __fastcall hook_save(Obj context,Obj stream,Obj *table) {
    unsigned used=0;for(unsigned i=kOldSlots;i<kSlots;++i)used+=stands(table[i]);
    *save_slots=used?kSlots:kOldSlots;
    next_save(context,stream,table);
    editor_log("scenario_editor_officer_room_save",used,*save_slots);
}
static void __fastcall hook_load(Obj context,Obj stream,Obj *table) {   // a save says how many it holds: nobody of the game before stays behind them
    unsigned cleared=0;
    for(unsigned i=kOldSlots;i<kSlots;++i)if(stands(table[i])) {fn<void(__fastcall *)(Obj)>(GA_229060)(table[i]);++cleared;}
    next_load(context,stream,table);
    editor_log("scenario_editor_officer_room_load",cleared,0);
}
// ---- the file of the officers behind the 150th: a head, then the records as they are in memory (plain numbers and texts, 8..49Fh)
struct Head {char magic[8];uint32_t record,count,check,zero;};
constexpr char kMagic[8]={'S','1','4','M','O','R','E','1'};
static bool list_ready;                      // this read of the game's file brought the ones behind it along
static std::wstring file() {return data_folder(L"officers")+L"\\officers_151.bin";}
static uint32_t sum(const uint8_t *p,size_t n) {uint32_t h=2166136261u;for(size_t i=0;i<n;++i)h=(h^p[i])*16777619u;return h;}
static void empty_record(Obj r) {reinterpret_cast<void(__fastcall *)(Obj)>(vslot(r,0x10))(r);}
static bool write_file(Obj manager) {
    constexpr size_t body=kRecord-8;std::vector<uint8_t> out(sizeof(Head)+(kNew-kOld)*body);
    for(unsigned i=kOld;i<kNew;++i)memcpy(out.data()+sizeof(Head)+(i-kOld)*body,record(manager,i)+8,body);
    Head h{};memcpy(h.magic,kMagic,8);h.record=kRecord;h.count=kNew-kOld;h.check=sum(out.data()+sizeof(Head),out.size()-sizeof(Head));memcpy(out.data(),&h,sizeof(h));
    const std::wstring name=file(),part=name+L".new",before=name+L".bak";
    const HANDLE f=CreateFileW(part.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(f==INVALID_HANDLE_VALUE)return false;
    DWORD n=0;const bool whole=WriteFile(f,out.data(),static_cast<DWORD>(out.size()),&n,nullptr) && n==out.size() && FlushFileBuffers(f);CloseHandle(f);
    if(!whole) {DeleteFileW(part.c_str());return false;}
    CopyFileW(name.c_str(),before.c_str(),FALSE);
    return MoveFileExW(part.c_str(),name.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
}
static bool read_one(const std::wstring &name,std::vector<uint8_t> &in) {
    const HANDLE f=CreateFileW(name.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);if(f==INVALID_HANDLE_VALUE)return false;
    const size_t want=sizeof(Head)+(kNew-kOld)*(kRecord-8);in.assign(want+1,0);DWORD n=0;
    const bool got=ReadFile(f,in.data(),static_cast<DWORD>(in.size()),&n,nullptr) && n==want;CloseHandle(f);if(!got)return false;
    Head h;memcpy(&h,in.data(),sizeof(h));
    return !memcmp(h.magic,kMagic,8) && h.record==kRecord && h.count==kNew-kOld && h.check==sum(in.data()+sizeof(Head),want-sizeof(Head));
}
static unsigned read_file(Obj manager) {   // 0 = nothing there, 1 = read, 2 = the copy before it, 3 = neither can be read (both are kept)
    for(unsigned i=kOld;i<kNew;++i)empty_record(record(manager,i));
    std::vector<uint8_t> in;const std::wstring name=file();
    if(GetFileAttributesW(name.c_str())==INVALID_FILE_ATTRIBUTES && GetFileAttributesW((name+L".bak").c_str())==INVALID_FILE_ATTRIBUTES)return 0;
    const unsigned r=read_one(name,in)?1u:read_one(name+L".bak",in)?2u:3u;
    if(r==3) {fail_note::add("editor.officers","own file");return r;}
    for(unsigned i=kOld;i<kNew;++i)memcpy(record(manager,i)+8,in.data()+sizeof(Head)+(i-kOld)*(kRecord-8),kRecord-8);
    return r;
}
static bool lost_file;                       // our file is there and cannot be read: it is not written over by an empty list
static void __fastcall hook_close_read(Obj stream) {   // the game has read its 150: is there more in the file?
    const Obj manager=fn<Obj(__fastcall *)()>(GA_208DD0)();unsigned more=0;
    for(unsigned i=kOld;manager && i<kNew;++i,++more) {
        const Obj r=record(manager,i);empty_record(r);
        if(!reinterpret_cast<ReadFn>(vslot(r,0x28))(r,stream)) {empty_record(r);break;}
    }
    next_close_read(stream);
    if(more) {for(unsigned i=kOld+more;i<kNew;++i)empty_record(record(manager,i));list_ready=true;lost_file=false;const bool kept=write_file(manager);editor_log("scenario_editor_officer_room_taken",more,kept?1:0);}
}
template<unsigned N> static int __fastcall hook_list_load(Obj manager) {
    list_ready=false;const int r=next_list_load[N](manager);
    if(!list_ready) {const unsigned how=read_file(manager);lost_file=how==3;editor_log("scenario_editor_officer_room_file",how,static_cast<unsigned>(r));}
    return r;
}
static void __fastcall hook_close_write(Obj stream) {
    next_close_write(stream);
    const Obj manager=fn<Obj(__fastcall *)()>(GA_208DD0)();if(!manager)return;
    unsigned used=0;for(unsigned i=kOld;i<kNew;++i) {const Obj r=record(manager,i);used+=reinterpret_cast<int(__fastcall *)(Obj)>(vslot(r,8))(r)!=0;}
    if(!used && (lost_file || GetFileAttributesW(file().c_str())==INVALID_FILE_ATTRIBUTES))return;
    const bool kept=write_file(manager);if(kept)lost_file=false;else fail_note::add("editor.officers","write");
    editor_log("scenario_editor_officer_room_kept",used,kept?1:0);
}
static int __fastcall hook_record(Obj r,Obj stream) {   // a record of his patch is 4 bytes longer (kind 5, a second and third spouse): passed over
    const int ok=next_record(r,stream);
    if(!ok || sedit::field<int>(stream,0x20)!=1 || sedit::field<uint16_t>(r,0xA)<5)return ok;
    uint8_t rest[4]={};
    if(sedit::field<uint8_t>(stream,0x8C))fn<void(__fastcall *)(Obj,void *,int)>(GA_3F9AE0)(stream,rest,4);
    fn<void(__fastcall *)(Obj,void *,int)>(GA_3FCBD0)(stream,rest,4);
    sedit::field<uint16_t>(r,0xA)=4;return sedit::field<int>(stream,0x50)==0;
}
// ---- in
static Obj span_relay(const Span &s) {
    Code c{begin()};const Obj first=c.at;
    for(unsigned i=0;i<s.code_len;++i)c.put({static_cast<unsigned char>(s.code[i])});
    c.jump(image+GA(s.id)+s.at+s.len);at_now=c.at;return first;
}
static Obj own_relay(unsigned which) {
    Code c{begin()};const Obj first=c.at;
    if(which==0) {   // 317647: mov dword [rsp+38h],73Bh, the flags stay
        c.put({0x8B,0x05});c.rip(save_slots,0);c.put({0x89,0x44,0x24,0x38});c.jump(image+GA(GA_317630)+0x1F);
    } else if(which==1) {   // 61ACE9: cmp rsi,rax; je 61AD3C; lea rdi,[rbp-60h]
        c.put({0x48,0x3B,0xF0,0x74,24,0x48,0xBF});c.u64(buffer);c.jump(image+GA(GA_61A700)+0x5F2);c.jump(image+GA(GA_61A700)+0x63C);
    } else {   // 61B371: lea rsi,[rax+8]; lea rdi,[rbp-60h]; mov r14d,96h
        c.put({0x48,0x8D,0xB0});c.u32(kList);c.put({0x48,0xBF});c.u64(buffer);c.put({0x41,0xBE});c.u32(kNew);c.jump(image+GA(GA_61A700)+0xC7F);
    }
    at_now=c.at;return first;
}
static Obj ask_relay(const Ask &s) {
    Code c{begin()};const Obj first=c.at;
    for(unsigned i=0;i<s.len;++i)c.put({static_cast<unsigned char>(s.code[i])});
    c.jump(image+GA(s.target));at_now=c.at;return first;
}
struct Own {unsigned id,at;unsigned char len;const char *before;};
static const Own own[kOwnSpans]={{GA_317630,0x17,8,"\xC7\x44\x24\x38\x3B\x07\x00\x00"},{GA_61A700,0x5E9,9,"\x48\x3B\xF0\x74\x4E\x48\x8D\x7D\xA0"},
    {GA_61A700,0xC71,14,"\x48\x8D\x70\x08\x48\x8D\x7D\xA0\x41\xBE\x96\x00\x00\x00"}};
// All places go in, or none does. Called with the longer world block made and its constructor not run yet: no officer exists.
static void enter() {
    if(on || listed!=kHooks || pointer(image,GA(GA_2780F60)) || pointer(image,GA(GA_2146670)))return;
    unsigned bad=kHooks;
    for(unsigned i=0;i<kHooks && bad==kHooks;++i) {const int r=layout->rehook(handles[i]);if(r!=LAYOUT_REHOOK_DONE && r!=LAYOUT_REHOOK_ACTIVE)bad=i;}
    on=bad==kHooks;
    if(!on) {for(unsigned i=0;i<=bad;++i)layout->unhook(handles[i]);fail_note::add("editor.officers","in %u",bad);}
    else {sedit::person_room.last_slot=kSlots-1;sedit::person_room.table=kTable;sedit::person_room.last_new=sedit::FirstNewPerson+kNew-1;}
    editor_log("scenario_editor_officer_room",on?1:0,bad);
}
static void install() {
    static_assert(sedit::FirstNewPerson+kNew-1==4000 && sedit::MaxPerson+1==kOldSlots,"numbers and entries");
    if(layout->size<offsetof(San14LayoutApiV1,hook_patch)+sizeof(void *) || !layout->hook_span || !layout->rehook || !layout->unhook)return;
    if(!GA(GA_2780F60) || !GA(GA_2146670) || pointer(image,GA(GA_2780F60)) || pointer(image,GA(GA_2146670)) || base_ext_hooks::world_handles[0]<=0)return;
    for(unsigned id:{GA_208DD0,GA_229060,GA_331780,GA_3F9AE0,GA_3FCBD0})if(!GA(id)) {fail_note::add("editor.officers","id=%u",id);return;}   // the originals its hooks call
    unsigned bad=0;
    for(;bad<kSpans;++bad) {const Span &s=spans[bad];if(!GA(s.id) || memcmp(image+GA(s.id)+s.at,s.before,s.len))break;}
    if(bad==kSpans)for(const Own &o:own) {if(!GA(o.id) || memcmp(image+GA(o.id)+o.at,o.before,o.len))break;++bad;}
    static const uint8_t block[5]={0xB9,0x88,0x72,0x08,0x00},manager[5]={0xB9,0x58,0x51,0x0B,0x00};   // mov ecx,87288h; mov ecx,B5158h
    if(bad!=kSpans+kOwnSpans || !GA(GA_335910) || memcmp(image+GA(GA_335910)+0x17,block,5) || !GA(GA_2178C0) || memcmp(image+GA(GA_2178C0)+0x17,manager,5)) {
        fail_note::add("editor.officers","bytes %u",bad);editor_log("scenario_editor_officer_room_rejected",bad,0);return;
    }
    const uintptr_t base=reinterpret_cast<uintptr_t>(image);
    for(uintptr_t offset=uintptr_t(3)<<24;!relays && offset<uintptr_t(7)<<28;offset+=uintptr_t(1)<<16)
        relays=static_cast<Obj>(VirtualAlloc(reinterpret_cast<void *>((base+offset)&~uintptr_t(0xFFFF)),kCodeSize+4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    buffer=static_cast<Obj>(VirtualAlloc(nullptr,static_cast<size_t>(kNew)*kRecord,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!relays || !buffer)return;
    at_now=relays;save_slots=reinterpret_cast<volatile unsigned *>(relays+kCodeSize);*save_slots=kOldSlots;
    Obj span_at[kSpans],own_at[kOwnSpans],ask_at[kAsks];
    for(unsigned i=0;i<kSpans;++i)span_at[i]=span_relay(spans[i]);
    for(unsigned i=0;i<kOwnSpans;++i)own_at[i]=own_relay(i);
    for(unsigned i=0;i<kAsks;++i)ask_at[i]=ask_relay(asks[i]);
    DWORD was=0;
    if(static_cast<size_t>(at_now-relays)>kCodeSize || !VirtualProtect(relays,kCodeSize,PAGE_EXECUTE_READ,&was) || !FlushInstructionCache(GetCurrentProcess(),relays,kCodeSize))return;
    const auto keep=[&](int h) {if(listed<kHooks && h>0 && layout->unhook(h)==LAYOUT_UNHOOK_REMOVED)handles[listed++]=h;};
    for(unsigned i=0;i<kSpans;++i)keep(layout->hook_span(RoomOwner,GA(spans[i].id)+spans[i].at,reinterpret_cast<const uint8_t *>(spans[i].before),spans[i].len,span_at[i],LAYOUT_ALL_OR_NONE));
    for(unsigned i=0;i<kOwnSpans;++i)keep(layout->hook_span(RoomOwner,GA(own[i].id)+own[i].at,reinterpret_cast<const uint8_t *>(own[i].before),own[i].len,own_at[i],LAYOUT_ALL_OR_NONE));
    static void *next_ask[kAsks];
    for(unsigned i=0;i<kAsks;++i)keep(layout->hook_call(RoomOwner,GA(asks[i].id)+asks[i].at,GA(asks[i].target),ask_at[i],&next_ask[i],LAYOUT_ALL_OR_NONE));
    struct Call {unsigned site,target;void *to,**next;};
#define ROOM_FN(f) reinterpret_cast<void *>(f)
#define ROOM_NEXT(p) reinterpret_cast<void **>(p)
    const Call calls[kCalls-1]={{GA(GA_2178C0)+0x1C,GA(GA_3F90E0),ROOM_FN(&hook_manager),ROOM_NEXT(&next_manager)},
        {GA(GA_61A700)+0x5CF,GA(GA_FFBD7C),ROOM_FN(&hook_make),ROOM_NEXT(&next_make)},
        {GA(GA_61A700)+0xCE7,GA(GA_FFBE64),ROOM_FN(&hook_unmake<0>),ROOM_NEXT(&next_unmake[0])},{GA(GA_61A700)+0xD06,GA(GA_FFBE64),ROOM_FN(&hook_unmake<1>),ROOM_NEXT(&next_unmake[1])},
        {GA(GA_3221E0)+0x515,GA(GA_317630),ROOM_FN(&hook_save),ROOM_NEXT(&next_save)},{GA(GA_31BDB0)+0x13,GA(GA_319000),ROOM_FN(&hook_load),ROOM_NEXT(&next_load)},
        {GA(GA_213B20)+0xC4,GA(GA_208DE0),ROOM_FN(&hook_list_load<0>),ROOM_NEXT(&next_list_load[0])},{GA(GA_4FFBA0)+0x26,GA(GA_208DE0),ROOM_FN(&hook_list_load<1>),ROOM_NEXT(&next_list_load[1])},
        {GA(GA_208DE0)+0x36A,GA(GA_3F9BD0),ROOM_FN(&hook_close_read),ROOM_NEXT(&next_close_read)},{GA(GA_2091B0)+0x1DE,GA(GA_3F9BD0),ROOM_FN(&hook_close_write),ROOM_NEXT(&next_close_write)}};
    for(const Call &c:calls)keep(layout->hook_call(RoomOwner,c.site,c.target,c.to,c.next,LAYOUT_ALL_OR_NONE));
    keep(layout->hook_vtable(RoomOwner,GA(GA_13A7298)+0x28,GA(GA_21AD60),ROOM_FN(&hook_record),ROOM_NEXT(&next_record),LAYOUT_ALL_OR_NONE));
#undef ROOM_FN
#undef ROOM_NEXT
    editor_log("scenario_editor_officer_room_listed",listed,kHooks);
    if(listed==kHooks)base_ext_hooks::world_grown=&enter;else fail_note::add("editor.officers","listed %u",listed);
}
}
