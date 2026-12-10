#pragma once
#include "game_addresses.h"
// Original (근거: 1a4a447d 이전 기록, docs/HISTORY.md), confirmed against retained runtime .text.
namespace diplomacy_intel {
const unsigned final_tail=GA(GA_818EC6),final_resume=GA(GA_818ECB),final_cleanup=GA(GA_818F76);
static const unsigned char final_tail_bytes[]={0xBA,1,0,0,0}; // one whole MOV EDX,1
struct Guard {unsigned rva,size;unsigned long long hash;};
static const Guard guards[]={
    {GA(GA_8133D0),0x4AA,GH(0x3FBFA1F2F5E1B5B5ull)},
    {GA(GA_812D70),0x1CC,GH(0x288CA184FE3FAFE9ull)},
    {GA(GA_813940),0x21B,GH(0xC17F8E7E0A6F4AB3ull)},
    {GA(GA_8180C0),0x509,GH(0x1893A8E667F8319Dull)},
    {GA(GA_818600),0xA00,GH(0xE3C884A87CC0638Eull)},
    {GA(GA_82C240),0x674,GH(0x65A79D2564DDB752ull)},
    {GA(GA_326ED0),0xFE,GH(0x5296296C509DCECFull)},
    {GA(GA_235150),0x59,GH(0x92EE204438A18200ull)},
    {GA(GA_826F70),0x89,GH(0x8DB4B8E861AD9B7Cull)},
    {GA(GA_809060),0x52,GH(0xECC636E43F2B9CD3ull)},
    {GA(GA_843680),0xDB,GH(0x3151C6539772611Bull)},
    {GA(GA_858910),0x17E,GH(0x92BDE9D5CED9AC82ull)},
    {GA(GA_83E4A0),0x134,GH(0x0268B9BBDA33271Aull)},
    {GA(GA_807710),0x28,GH(0x2FF5498767FD9756ull)},
#ifndef NO_RUNTIME_LOG
    {GA(GA_3FDAF0),0x40,GH(0x0E4B260EF2CB0585ull)},
#endif
};
struct Slot {unsigned rva,original;};
static const Slot slots[]={
    {GA(GA_1460C70),GA(GA_813940)},
    {GA(GA_1460C50),GA(GA_8133D0)},
    {GA(GA_1460C58),GA(GA_812D70)},
    {GA(GA_1462A50),GA(GA_807710)},
};
struct Site {unsigned rva,original;};
static const Site sites[]={
    {GA(GA_818E96),GA(GA_326ED0)},
    {GA(GA_813A6D),GA(GA_818600)},
#ifndef NO_RUNTIME_LOG
    {GA(GA_326F43),GA(GA_3FDAF0)}, // Original six-argument draw, diagnostic pass-through only.
#endif
};
}
