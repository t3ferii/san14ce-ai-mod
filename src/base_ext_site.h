#pragma once
// The entry patch of the base number extension (native_base_ext.inl in SAN14_ScenarioEditor.dll, docs/BASE_EXT_PLAN.md stage 1) as another
// module sees it. 22F5B0 22F7D0 233FF0 234570 start with `mov rax,[rip+q]` (48 8B 05 rel32, 7 bytes); the hook puts E9 rel32 90 90 there and
// its relay runs that same instruction, so without an extension block the function is still the original one. path_fast hashes 233FF0 and
// 234570 before it starts: it reads the seven bytes back through original_byte() when the relay carries our tag, and refuses any other change.
// No variables here: each DLL compiles its own copy.
#include <windows.h>
#include <stdint.h>
#include <string.h>
namespace base_ext_site {
constexpr unsigned kHead=7,kTagBytes=8;
constexpr unsigned char kTag[kTagBytes]={'B','X','E','S','I','T','E','1'};   // right before the relay entry
// 32E3B0 (number -> base, native_base_create.inl) starts with 44 8B CA 4C 8B D1: E9 rel32 90 there, and the relay runs those two instructions.
constexpr unsigned kBaseHead=6;
constexpr unsigned char kBaseBytes[kBaseHead]={0x44,0x8B,0xCA,0x4C,0x8B,0xD1};
inline bool ours(const unsigned char *module,unsigned rva,unsigned head=kHead) {
    const unsigned char *at=module+rva;
    if(!rva || at[0]!=0xE9 || at[5]!=0x90 || (head>6 && at[6]!=0x90))return false;
    int rel;memcpy(&rel,at+1,4);
    const unsigned char *tag=at+5+rel-kTagBytes;
    MEMORY_BASIC_INFORMATION m{};
    if(!VirtualQuery(tag,&m,sizeof(m)) || m.State!=MEM_COMMIT || m.Type!=MEM_PRIVATE || (m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return false;
    if(tag+kTagBytes>static_cast<const unsigned char *>(m.BaseAddress)+m.RegionSize)return false;
    return !memcmp(tag,kTag,kTagBytes);
}
// Byte i (0..6) of the original first instruction of the function at rva; q = RVA of the world pointer.
inline unsigned char original_byte(unsigned rva,unsigned q,unsigned i) {
    const int rel=static_cast<int>(q)-static_cast<int>(rva+kHead);
    unsigned char code[kHead]={0x48,0x8B,0x05};memcpy(code+3,&rel,4);
    return code[i];
}
}
