// Small tables of the corps screens with one cell per city number, 2026-12-26 (imjin1226-49, docs/BASE_EXT_CREATE.md 10-26). Included by
// native_base_wide.inl inside namespace base_ext_hooks. Five functions of the original keep a table of 52 cells and write to it by city number
// (22F5B0) without a check. A new city is 62..127, so the write went past the table:
//  72D920 7974C0   choosing the cities of a new corps: the state object (5D8h bytes) at +4F0h. City 62 is +5E8h, past the end of the block.
//  71ECB0          a handler of the same screen: two tables of the stack; cities 122 and 123 are the return address.
//  73ED40          the corps window's OK for the first corps: a table of the stack.
//  62ADC0          영지 섞기 of the 무장 설정 screen: tables of 52 of the stack, and the lists of a city's neighbours are read by its number too. The cities
//                  are dealt out in joined groups, so it cannot go on without the new ones: while there are new cities it does nothing.
// Relays send the numbers above 51 to tables of ours (Data::district mark legion, 128 cells) and the loops that read a table (6CC170, 73ED40) go
// on through ours after cell 51. Numbers the original knows run its own instructions. In with group Cities. UI thread only.
enum SideKind : unsigned char {ClearDistrict,ClearMark,ClearLegion,PutEdi,PutEbx,PutMark,PutLegion,AskMark,WalkDistrict,WalkLegion,Nothing};
struct SideSite {unsigned id,at;SideKind kind;unsigned char len;const char *bytes;};
static const SideSite side_sites[]={
    {GA_72D920,0x122,ClearDistrict,7,"\x48\x8D\x86\xF0\x04\x00\x00"},                                 // lea rax,[rsi+4F0h]: the table is cleared
    {GA_72D920,0x1C7,PutEdi,10,"\x48\x63\xC8\x89\xBC\x8E\xF0\x04\x00\x00"},                           // movsxd rcx,eax; mov [rsi+rcx*4+4F0h],edi
    {GA_7974C0,0x114,PutEbx,10,"\x48\x63\xC8\x89\x9C\x8D\xF0\x04\x00\x00"},                           // movsxd rcx,eax; mov [rbp+rcx*4+4F0h],ebx
    {GA_6CC170,0x375,WalkDistrict,9,"\x83\xFE\x34\x0F\x82\x72\xFF\xFF\xFF"},                          // cmp esi,34h; jb 6CC460
    {GA_71ECB0,0xE7,ClearMark,6,"\x41\xB8\xD0\x00\x00\x00"},                                          // mov r8d,0D0h: the first table is cleared
    {GA_71ECB0,0x1B9,PutMark,11,"\x48\x63\xC8\xC7\x44\x8D\xA0\x01\x00\x00\x00"},                      // movsxd rcx,eax; mov dword [rbp+rcx*4-60h],1
    {GA_71ECB0,0x2A8,PutMark,11,"\x48\x63\xC8\xC7\x44\x8D\x70\x01\x00\x00\x00"},                      // the same in the second table
    {GA_71ECB0,0x368,AskMark,17,"\x48\x63\xC8\x83\x7C\x8D\xA0\x00\x75\x60\x83\x7C\x8D\x70\x00\x75\x59"},   // in neither table? else 71F082
    {GA_73ED40,0x21D,ClearLegion,6,"\x41\xB8\xA0\x01\x00\x00"},                                       // mov r8d,1A0h: the table is cleared
    {GA_73ED40,0x2CF,PutLegion,8,"\x48\x63\xC8\x48\x89\x5C\xCD\xB0"},                                 // movsxd rcx,eax; mov [rbp+rcx*8-50h],rbx
    {GA_73ED40,0x385,WalkLegion,5,"\x83\xFB\x34\x72\xA6"},                                           // cmp ebx,34h; jb 73F070
    {GA_62ADC0,0x009,Nothing,5,"\x55\x56\x57\x41\x54"}};                                              // push rbp, rsi, rdi, r12: the entry; ret
constexpr unsigned kSideSites=sizeof(side_sites)/sizeof(side_sites[0]),kSideAt=kCheckAt+kCheckSites*kCheckStub,kSideStub=128;
static_assert(kSideAt+kSideSites*kSideStub<=kCode,"the relays of the corps screens fit the code page");
static int side_handles[kSideSites];
static Obj side_entry(unsigned i) {return relay+kSideAt+i*kSideStub;}
static void emit_side(unsigned which) {
    const SideSite &s=side_sites[which];const Obj from=image+GA(s.id)+s.at;
    Code c{side_entry(which)};
    const auto original=[&](unsigned i,unsigned end){for(;i<end;++i)c.put({static_cast<unsigned char>(s.bytes[i])});};
    const auto over=[&](unsigned char jcc){c.put({jcc,0});return c.at;};                                              // a short jump, landed by here()
    const auto here=[&](Obj jump){jump[-1]=static_cast<unsigned char>(c.at-jump);};
    switch(s.kind) {
    case Nothing:c.put({0xC3});return;
    case ClearDistrict:case ClearMark:case ClearLegion: {
        const volatile void *const cells=s.kind==ClearDistrict?static_cast<const volatile void *>(data->district):s.kind==ClearMark?static_cast<const volatile void *>(data->mark):data->legion;
        c.put({0x50,0x51,0x57,0x48,0x8D,0x3D});c.rip(cells,0);c.put({0xB9});c.u32(s.kind==ClearLegion?256:128);        // push rax rcx rdi; lea rdi,[table]; mov ecx,dwords
        c.put({0x33,0xC0,0xF3,0xAB,0x5F,0x59,0x58});original(0,s.len);break;                                           // xor eax,eax; rep stosd; pop
    }
    case PutEdi:case PutEbx:case PutMark:case PutLegion: {
        original(0,3);c.put({0x83,0xF9,0x34});const Obj ours=over(0x73);original(3,s.len);c.jump(from+s.len);          // cmp ecx,34h; jae ours
        here(ours);c.put({0x83,0xF9,0x7F});const Obj out=over(0x77);c.put({0x50,0x48,0x8D,0x05});                      // cmp ecx,7Fh; ja out; push rax; lea rax,[table]
        c.rip(s.kind==PutMark?static_cast<const volatile void *>(data->mark):s.kind==PutLegion?static_cast<const volatile void *>(data->legion):data->district,0);
        if(s.kind==PutEdi)c.put({0x89,0x3C,0x88});else if(s.kind==PutEbx)c.put({0x89,0x1C,0x88});                       // mov [rax+rcx*4],edi / ebx
        else if(s.kind==PutMark)c.put({0xC7,0x04,0x88,1,0,0,0});else c.put({0x48,0x89,0x1C,0xC8});                      // mov dword [rax+rcx*4],1 / mov [rax+rcx*8],rbx
        c.put({0x58});here(out);break;
    }
    case AskMark: {
        original(0,3);c.put({0x83,0xF9,0x34});const Obj ours=over(0x73);
        original(3,8);const Obj first=over(0x75);original(10,15);const Obj second=over(0x75);c.jump(from+s.len);
        here(ours);c.put({0x83,0xF9,0x7F});const Obj none=over(0x77);c.put({0x50,0x48,0x8D,0x05});c.rip(data->mark,0);
        c.put({0x83,0x3C,0x88,0,0x58});const Obj third=over(0x74);                                                     // cmp dword [rax+rcx*4],0; pop rax; je: in neither
        here(first);here(second);c.jump(from+10+static_cast<signed char>(s.bytes[9]));
        here(none);here(third);break;
    }
    case WalkDistrict:case WalkLegion: {
        const bool d=s.kind==WalkDistrict;int back=0;if(d)memcpy(&back,s.bytes+5,4);else back=static_cast<signed char>(s.bytes[4]);
        original(0,3);const Obj below=over(0x72),past=over(0x75);                                                       // jb again; jne past
        c.put({static_cast<unsigned char>(d?0xBE:0xBB)});c.u32(sedit::FirstNewBase);                                    // mov esi / ebx,62
        c.put({static_cast<unsigned char>(d?0x4C:0x48),0x8D,0x35});                                                    // lea r14 / rsi,[our cell 62]
        c.rip(d?static_cast<const volatile void *>(data->district+sedit::FirstNewBase):data->legion+sedit::FirstNewBase,0);
        here(below);const Obj again=c.at;c.jump(from+s.len+back);
        here(past);c.put({0x81,static_cast<unsigned char>(d?0xFE:0xFB)});c.u32(128);                                    // cmp esi / ebx,80h; jb again
        c.put({0x72,0});c.at[-1]=static_cast<unsigned char>(again-c.at);break;
    }
    }
    c.jump(from+s.len);
}
static void emit_sides() {for(unsigned i=0;i<kSideSites;++i)emit_side(i);}
static bool side_expected(unsigned i) {const SideSite &s=side_sites[i];return GA(s.id) && !memcmp(image+GA(s.id)+s.at,s.bytes,s.len);}
static unsigned install_sides() {   // registered and taken out again; the places that went well
    unsigned ok=0;
    for(unsigned i=0;i<kSideSites;++i) {
        const SideSite &s=side_sites[i];
        const int h=side_handles[i]=layout->hook_span(BaseWideOwner,GA(s.id)+s.at,reinterpret_cast<const uint8_t *>(s.bytes),s.len,side_entry(i),LAYOUT_ALL_OR_NONE);
        ok+=h>0 && layout->unhook(h)==LAYOUT_UNHOOK_REMOVED;
    }
    return ok;
}
