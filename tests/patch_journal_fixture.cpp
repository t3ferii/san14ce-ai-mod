// compat1211-21: src/patch_journal.h on a private executable page (mock, not in-game). Covers: writes kept only inside a row scope,
// a restore that undoes the row's last write cancels it, two swaps in one 16-byte block replay in order, pointer / rel32 entries,
// Layout handles through the given unhook / rehook, a changed place rolls the whole replay back, drop and forget_layout.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstring>
#include "../src/patch_journal.h"
static int failed=0,checks=0;
static void check(bool ok,const char *what) {++checks;if(!ok){++failed;std::printf("FAIL %s\n",what);}}
static int unhooks=0,rehooks=0,refuse_rehook=0;
static int fake_unhook(int) {++unhooks;return 0;}
static int fake_rehook(int handle) {++rehooks;return handle==refuse_rehook?-3:0;}
// The game-side writer shapes: swap a whole block, write a pointer, write a rel32 - each reported like native_patch_core.inl does.
// compat1211-27: a later layer of ours (the diagnostic cost profile) wraps a slot; its next cell stands for the slot.
static unsigned char *wrapped_slot=nullptr,*wrapped_cell=nullptr;
static unsigned char *__cdecl fake_cell(unsigned char *slot) {return slot==wrapped_slot?wrapped_cell:nullptr;}
static bool swap16(unsigned char *at,const unsigned char *from,const unsigned char *to) {
    if(!patch_journal::write16(at,from,to))return false;
    patch_journal::note(patch_journal::kCode16,at,from,to);return true;
}
int main() {
    auto page=static_cast<unsigned char *>(VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE));
    if(!page)return 2;
    unsigned char *block=page+0x100;   // 16-byte aligned
    unsigned char b0[16],b1[16],b2[16];
    for(int i=0;i<16;++i)b0[i]=static_cast<unsigned char>(0x10+i);
    memcpy(block,b0,16);
    // outside any scope: nothing kept
    memcpy(b1,b0,16);b1[2]=0xE8;
    check(swap16(block,b0,b1) && patch_journal::count==0,"a write outside a row scope is not kept");
    check(patch_journal::original_byte(block+2)==b0[2] && patch_journal::original_byte(block+3)==b0[3],
          "compat1211-23: an unscoped write still keeps the game's byte for late original-byte checks");
    check(patch_journal::original_byte(page)==page[0],"a place this module never wrote reads as it is");
    check(swap16(block,b1,b0),"put back");
    check(patch_journal::original_byte(block+2)==b0[2],"the first bytes found stay after the write is put back");
    {   // refactor1214-21: the day timing's CALL 44E72F (4 bytes at the block start) and then the CALL 44E736 (the whole block)
        unsigned char *two=page+0x200,was[16],now[16];
        for(int i=0;i<16;++i)was[i]=static_cast<unsigned char>(0x60+i);
        memcpy(two,was,16);memset(two,0xAA,4);patch_journal::note(patch_journal::kRel32,two,was,two);
        unsigned char mid[16];memcpy(mid,two,16);memcpy(now,mid,16);memset(now+7,0xBB,4);
        check(swap16(two,mid,now),"a block write over a shorter record");
        bool same=true;for(int i=0;i<16;++i)same=same && patch_journal::original_byte(two+i)==was[i];
        check(same,"every byte of the block reads as the game's, the shorter record's four included");
    }
    {
        patch_journal::Scope scope(7);
        // two links in one block (call_publish rebuilds from the block as it is): b0 -> b1 -> b2
        memcpy(b2,b1,16);b2[9]=0xE9;
        check(swap16(block,b0,b1) && swap16(block,b1,b2),"two swaps in one block");
        // pointer slot and rel32
        void **slot=reinterpret_cast<void **>(page+0x200);void *orig=page+0x800,*mine=page+0x900;*slot=orig;
        void *was=*slot;
        check(patch_journal::write8(page+0x200,reinterpret_cast<unsigned char *>(&was),reinterpret_cast<unsigned char *>(&mine)),"pointer write");
        patch_journal::note(patch_journal::kPointer,page+0x200,&was,&mine);
        int rel_old=0x11223344,rel_new=0x55667788;memcpy(page+0x30D,&rel_old,4);
        check(patch_journal::write4(page+0x30D,reinterpret_cast<unsigned char *>(&rel_old),reinterpret_cast<unsigned char *>(&rel_new)),"rel32 write");
        patch_journal::note(patch_journal::kRel32,page+0x30D,&rel_old,&rel_new);
        patch_journal::note_layout(41);patch_journal::note_layout(42);
        // a publish that is restored again inside the install cancels out
        unsigned char *other=page+0x400;memcpy(other,b0,16);
        check(swap16(other,b0,b1) && swap16(other,b1,b0),"publish then restore");
    }
    patch_journal::Size z=patch_journal::size(7);
    check(z.code==2 && z.pointer==1 && z.rel==1 && z.layout==2,"row 7: 2 swaps (the restored pair cancelled), 1 pointer, 1 rel32, 2 handles");
    // off: everything back to the original, Layout handles unhooked
    patch_journal::Replay r=patch_journal::replay(7,false,&fake_unhook,&fake_rehook);
    void *now=*reinterpret_cast<void **>(page+0x200);int rel_now=0;memcpy(&rel_now,page+0x30D,4);
    check(r.ok && r.done==6 && !memcmp(block,b0,16) && now==page+0x800 && rel_now==0x11223344 && unhooks==2,"off restores every place");
    // on: forward again
    r=patch_journal::replay(7,true,&fake_unhook,&fake_rehook);
    now=*reinterpret_cast<void **>(page+0x200);memcpy(&rel_now,page+0x30D,4);
    check(r.ok && !memcmp(block,b2,16) && now==page+0x900 && rel_now==0x55667788 && rehooks==2,"on writes every place again");
    // compat1211-25: read-back. Layout handles report installed (1) here; the block's last write, the pointer and the rel32 match.
    {
        auto installed=[](int)->int {return 1;};
        patch_journal::Check c=patch_journal::verify(7,true,installed);
        check(c.places==5 && c.bad==0,"verify on: 1 block (last write decides), pointer, rel32, 2 handles - all ours");
        c=patch_journal::verify(7,false,installed);
        check(c.bad==5 && c.first==block,"verify off while on: every place differs, the first is the block");
        const unsigned char keep=block[0];block[0]^=0xFF;   // a byte the row never changed
        c=patch_journal::verify(7,true,installed);
        check(c.bad==0,"verify compares only the bytes the row changed");
        block[0]=keep;
    }
    // another writer changed the pointer: off fails there and undoes what it already did (the row stays fully on)
    void *foreign=page+0xA00;*reinterpret_cast<void **>(page+0x200)=foreign;
    r=patch_journal::replay(7,false,&fake_unhook,&fake_rehook);
    memcpy(&rel_now,page+0x30D,4);
    check(!r.ok && !memcmp(block,b2,16) && rel_now==0x55667788 && *reinterpret_cast<void **>(page+0x200)==foreign,"a changed place: replay rolled back, nothing left half done");
    *reinterpret_cast<void **>(page+0x200)=page+0x900;
    // a Layout rehook that fails rolls the on-replay back
    check(patch_journal::replay(7,false,&fake_unhook,&fake_rehook).ok && !memcmp(block,b0,16),"off again");
    {
        auto removed=[](int)->int {return 6;};
        patch_journal::Check c=patch_journal::verify(7,false,removed);
        check(c.places==5 && c.bad==0,"verify off: the first write's before-bytes back at every place, handles removed");
    }
    refuse_rehook=42;
    r=patch_journal::replay(7,true,&fake_unhook,&fake_rehook);
    check(!r.ok && !memcmp(block,b0,16) && *reinterpret_cast<void **>(page+0x200)==page+0x800,"a refused rehook: the row stays off");
    refuse_rehook=0;
    // forget_layout / drop
    patch_journal::forget_layout(42);
    check(patch_journal::size(7).layout==1,"a handle the module took back is never rehooked");
    patch_journal::drop(7);
    z=patch_journal::size(7);
    check(z.code==0 && z.pointer==0 && z.rel==0 && z.layout==0 && patch_journal::replay(7,true,&fake_unhook,&fake_rehook).done==0,"a dropped row has nothing to replay");
    check(!patch_journal::replay(300,true,&fake_unhook,&fake_rehook).ok,"row out of range");
    // compat1211-27: row 9 wrote a pointer slot, then a trace wrapped the slot (its cell = the hook below it)
    {
        void **slot=reinterpret_cast<void **>(page+0x300),**next=reinterpret_cast<void **>(page+0x308);
        void *game=page+0x900,*hook=page+0xA00,*wrapper=page+0xB00;
        *slot=game;
        {patch_journal::Scope s(9);void *from=game,*to=hook;*slot=hook;patch_journal::note(patch_journal::kPointer,reinterpret_cast<unsigned char *>(slot),&from,&to);}
        *next=hook;*slot=wrapper;   // the trace: slot -> wrapper, wrapper calls *next
        check(patch_journal::verify(9,true,nullptr).bad==1,"without the cell a wrapped slot reads as changed");
        wrapped_slot=reinterpret_cast<unsigned char *>(slot);wrapped_cell=reinterpret_cast<unsigned char *>(next);
        patch_journal::pointer_cell=&fake_cell;
        check(patch_journal::verify(9,true,nullptr).bad==0,"compat1211-27: on - the wrapper's next cell holds our hook");
        check(patch_journal::replay(9,false,&fake_unhook,&fake_rehook).ok && *next==game && *slot==wrapper,
              "compat1211-27: off - the cell goes back to the game function, the wrapper stays in the slot");
        check(patch_journal::verify(9,false,nullptr).bad==0,"compat1211-27: verify off through the cell");
        check(patch_journal::replay(9,true,&fake_unhook,&fake_rehook).ok && *next==hook && *slot==wrapper,"compat1211-27: on again through the cell");
        patch_journal::pointer_cell=nullptr;
    }
    VirtualFree(page,0,MEM_RELEASE);
    std::printf("{\"status\":\"%s\",\"checks\":%d,\"failed\":%d,\"live_game\":false}\n",failed?"patch_journal_failed":"patch_journal_passed",checks,failed);
    return failed?1:0;
}
