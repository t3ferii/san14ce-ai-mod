#pragma once
// compat1211-21 (user 2026-12-11 「기존코드를 고쳐서라도 실시간으로 훅을 걸고 끄는 방법을 찾아줘」, docs/SETTINGS_LIVE.md 2-2): the game-code
// writes each module row makes while its install() runs, so the title-screen mod window can take one feature's hooks out of the running
// game and put them back without a restart.
//  - The direct writers of native_patch_core.inl (replace_code16, call_write, patch_pointer / restore_pointer) and the Layout
//    registrations of native_layout_client.inl (remember / rollback_to) report here. Only writes made on a thread inside a Scope are kept
//    (split_run_modules / split_run_late_modules and the settings_live first install open one per row); every other write is ignored.
//  - A write that undoes this row's latest write at the same place (an install that published, then restored after a later failure)
//    cancels that entry; a failed install drops the whole row.
//  - off(row) writes every entry back in reverse order (before <- after), on(row) forward (after <- before), each only while the place
//    still holds the value the journal expects (16-byte CMPXCHG16B, pointer CAS, guarded rel32). One mismatch rolls the replay back:
//    the row stays exactly as it was and the caller keeps the old switch value (logged).
//  - Layout handles go back through unhook / rehook (SAN14_Layout.dll, callers pass the two functions).
// One copy per DLL (C++17 inline state). Rows of the convenience module table only; the combat module never replays.
#include <windows.h>
#include <intrin.h>
#include <string.h>
namespace patch_journal {
enum Kind : unsigned char {kDead=0,kCode16=1,kRel32=2,kPointer=3,kLayout=4};
struct Entry {unsigned char kind,row;unsigned char *at;unsigned char before[16],after[16];int handle;};
static const unsigned kMax=1536,kRows=256;
inline Entry entries[kMax];
inline unsigned count;
inline bool spoiled[kRows];   // the journal overflowed while this row installed: the row is never replayed
inline SRWLOCK lock=SRWLOCK_INIT;
inline thread_local int scope=-1;   // the module row whose install runs on this thread, -1 none
inline int set_scope(int row) {const int before=scope;scope=row>=0 && row<static_cast<int>(kRows)?row:-1;return before;}   // the row of this thread, the former one back
#ifdef SPLIT_PACKAGE
// s62b: a package's writes land in the convenience module's record (note below), so the row is set there (core.runtime journal_scope, bound
// by package_core.h). Unbound = the writes stay in the row the caller opened.
inline int (__cdecl *forward_scope)(int row);
struct Scope {
    int (__cdecl *set)(int row);int saved;
    explicit Scope(unsigned row):set(forward_scope),saved(set?set(row<kRows?static_cast<int>(row):-1):-1) {}
    ~Scope() {if(set)set(saved);}
    Scope(const Scope &)=delete;Scope &operator=(const Scope &)=delete;
};
#else
struct Scope {
    int saved;
    explicit Scope(unsigned row):saved(set_scope(row<kRows?static_cast<int>(row):-1)) {}
    ~Scope() {set_scope(saved);}
    Scope(const Scope &)=delete;Scope &operator=(const Scope &)=delete;
};
#endif
// compat1211-27 (local551 in-game: the diagnostic cost profile, ai_trace::install(false,true), wraps every AI node slot after the
// start, our hooks included): a pointer slot one of our own layers wrapped later is read and written through the cell that layer
// calls next (the hook below it). nullptr / no layer = the slot itself. Set by the convenience module (its trace), and handed to the
// combat module (SplitCombatLive::set_cell).
inline unsigned char *(__cdecl *pointer_cell)(unsigned char *slot)=nullptr;   // per-dll: the packages' rows stand in the convenience module's journal
inline unsigned char *cell(unsigned char *slot) {if(pointer_cell)if(unsigned char *c=pointer_cell(slot))return c;return slot;}
inline unsigned length(unsigned char kind) {return kind==kCode16?16u:kind==kRel32?4u:kind==kPointer?8u:0u;}
// compat1211-23: every game-code write of this module, inside a row scope or not, keeps the bytes it found first at that place.
// A late install's original-byte check reads through this module's own earlier hooks (local548: speed_buttons hashes the day-frame
// body 44DEE0, where duel_multi and season_rules had already put their CALLs, so its first install at the title was refused).
struct Origin {unsigned char *at;unsigned len;unsigned char before[16];};
inline const unsigned kOrigins=2048;
inline Origin origins[kOrigins];
inline unsigned origin_count;
inline SRWLOCK origin_lock=SRWLOCK_INIT;
inline void remember_origin(unsigned char *at,const void *before,unsigned len) {
    AcquireSRWLockExclusive(&origin_lock);
    bool known=false;
    // refactor1214-21: a shorter record at the same start does not cover this write. The diagnostic day timing writes the CALL 44E72F (4
    // bytes at 44E730) and then the CALL 44E736 (the 16-byte block 44E730): the second was dropped, so 44E737..44E73A read as patched and
    // the speed buttons' check of the day-frame body refused their first install at the title. original_byte takes the first match, so the
    // shorter record still answers for its own bytes.
    for(unsigned i=0;i<origin_count && !known;++i)known=origins[i].at==at && origins[i].len>=len;
    if(!known && origin_count<kOrigins) {Origin &o=origins[origin_count++];o.at=at;o.len=len;memcpy(o.before,before,len);}
    ReleaseSRWLockExclusive(&origin_lock);
}
// The game's byte at p before any write of this module (other modules' writes are read as they are).
#ifdef SPLIT_PACKAGE
// s56a: a package's writes are in the convenience module's record (note below), so its view is that module's (core.runtime
// original_byte, bound by package_core.h). Unbound = the byte as it is.
inline unsigned char (__cdecl *forward_original)(const unsigned char *p);
inline unsigned char original_byte(const unsigned char *p) {return forward_original?forward_original(p):*p;}
#else
inline unsigned char original_byte(const unsigned char *p) {
    unsigned char value=*p;
    AcquireSRWLockShared(&origin_lock);
    for(unsigned i=0;i<origin_count;++i) {
        const Origin &o=origins[i];
        if(p>=o.at && p<o.at+o.len) {value=o.before[p-o.at];break;}
    }
    ReleaseSRWLockShared(&origin_lock);
    return value;
}
#endif
#ifdef SPLIT_PACKAGE
// A feature package (PACKAGE_RULES 1.6) keeps no journal of its own: its writes go to the convenience module's note (core.runtime
// journal_note, bound by package_core.h), which keeps the origin and, inside the moved row's scope on this thread, the row entry.
inline void (__cdecl *forward_note)(unsigned kind,unsigned char *at,const void *before,const void *after);
inline void note(Kind kind,unsigned char *at,const void *before,const void *after) {if(forward_note)forward_note(kind,at,before,after);}
#else
inline void note(Kind kind,unsigned char *at,const void *before,const void *after) {
    const int row=scope;
    const unsigned len=length(kind);
    if(at && len)remember_origin(at,before,len);
    if(row<0 || !at || !len)return;
    AcquireSRWLockExclusive(&lock);
    bool cancelled=false;
    for(unsigned i=count;i>0;--i) {
        Entry &e=entries[i-1];
        if(e.kind==kDead || e.row!=row || e.at!=at)continue;
        if(e.kind==kind && !memcmp(e.after,before,len) && !memcmp(e.before,after,len)) {e.kind=kDead;cancelled=true;}
        break;
    }
    if(!cancelled) {
        if(count>=kMax)spoiled[row]=true;
        else {
            Entry &e=entries[count++];
            memset(&e,0,sizeof(e));e.kind=kind;e.row=static_cast<unsigned char>(row);e.at=at;
            memcpy(e.before,before,len);memcpy(e.after,after,len);
        }
    }
    ReleaseSRWLockExclusive(&lock);
}
#endif
inline void note_layout(int handle) {
    const int row=scope;
    if(row<0 || handle<=0)return;
    AcquireSRWLockExclusive(&lock);
    if(count>=kMax)spoiled[row]=true;
    else {Entry &e=entries[count++];memset(&e,0,sizeof(e));e.kind=kLayout;e.row=static_cast<unsigned char>(row);e.handle=handle;}
    ReleaseSRWLockExclusive(&lock);
}
// A Layout registration taken back by the module itself (Transaction rollback) is never rehooked.
inline void forget_layout(int handle) {
    if(handle<=0)return;
    AcquireSRWLockExclusive(&lock);
    for(unsigned i=0;i<count;++i)if(entries[i].kind==kLayout && entries[i].handle==handle)entries[i].kind=kDead;
    ReleaseSRWLockExclusive(&lock);
}
inline void drop(unsigned row) {
    AcquireSRWLockExclusive(&lock);
    for(unsigned i=0;i<count;++i)if(entries[i].row==row)entries[i].kind=kDead;
    ReleaseSRWLockExclusive(&lock);
}
struct Size {unsigned code=0,rel=0,pointer=0,layout=0;bool empty() const {return !code && !rel && !pointer && !layout;}};
inline Size size(unsigned row) {
    Size s;
    AcquireSRWLockShared(&lock);
    for(unsigned i=0;i<count;++i) {
        const Entry &e=entries[i];
        if(e.row!=row)continue;
        if(e.kind==kCode16)++s.code;else if(e.kind==kRel32)++s.rel;else if(e.kind==kPointer)++s.pointer;else if(e.kind==kLayout)++s.layout;
    }
    ReleaseSRWLockShared(&lock);
    return s;
}
// compat1211-25 (user 2026-12-11 「우리모드 훅이 정상 작동하는지 안하는지 지금 변경이 전과같이 작동한다는걸 어떻게 알 수 가있지?」):
// read every place of a row back. on = each byte this row changed holds the value its install wrote (the first install's bytes: a
// row taken out and put back is byte for byte the hook it was), Layout handles installed / chained / yielded to a peer; off = each
// such byte holds the game's value again, Layout handles removed / bypassed. Bytes the row never changed (the rest of a 16-byte
// block) are not compared. first = the first place that differs (or first_handle for a Layout handle).
struct Check {unsigned places=0,bad=0;const unsigned char *first=nullptr;int first_handle=0;};
inline Check verify(unsigned row,bool on,int (*layout_state)(int)) {
    Check c;
    AcquireSRWLockShared(&lock);
    for(unsigned i=0;i<count;++i) {
        const Entry &e=entries[i];
        if(e.row!=row || e.kind==kDead)continue;
        if(e.kind==kLayout) {
            ++c.places;
            const int st=layout_state?layout_state(e.handle):-1;
            // on: registered with the manager (pending, installed, chained, yielded or refused for a peer, as at start);
            // off: not written by us (yielded / refused / bypassed / removed). Stuck or unknown is always bad.
            const bool good=on?(st>=0 && st<=4):(st>=3 && st<=6);
            if(!good) {++c.bad;if(!c.first && !c.first_handle)c.first_handle=e.handle;}
            continue;
        }
        bool decides=true;   // on: the row's last write at this place decides it; off: its first
        for(unsigned j=on?i+1:0;j<(on?count:i) && decides;++j) {
            const Entry &o=entries[j];
            if(o.row==row && o.kind!=kDead && o.kind!=kLayout && o.at==e.at)decides=false;
        }
        if(!decides)continue;
        ++c.places;
        const unsigned len=length(e.kind);
        const unsigned char *want=on?e.after:e.before;
        const unsigned char *now=e.kind==kPointer?cell(e.at):e.at;   // compat1211-27: through a later layer of ours
        bool same=true;
        for(unsigned k=0;k<len && same;++k)if(e.before[k]!=e.after[k] && now[k]!=want[k])same=false;
        if(!same) {++c.bad;if(!c.first && !c.first_handle)c.first=e.at;}
    }
    ReleaseSRWLockShared(&lock);
    return c;
}
// ---- writers (absolute addresses; the same guarded forms as native_patch_core.inl) ----
inline bool write16(unsigned char *at,const unsigned char *expect,const unsigned char *put) {
    if(!IsProcessorFeaturePresent(PF_COMPARE_EXCHANGE128))return false;
    alignas(16) LONG64 comparison[2],desired[2];
    memcpy(comparison,expect,16);memcpy(desired,put,16);
    DWORD old=0,restored=0;
    if(!VirtualProtect(at,16,PAGE_EXECUTE_READWRITE,&old))return false;
    const bool ok=_InterlockedCompareExchange128(reinterpret_cast<volatile LONG64 *>(at),desired[1],desired[0],comparison)!=0;
    VirtualProtect(at,16,old,&restored);
    FlushInstructionCache(GetCurrentProcess(),at,16);
    return ok;
}
// rel32 that crosses a 16-byte block (call_write): one guarded write, as at install. Only the title screen replays, when no game
// thread runs these call sites.
inline bool write4(unsigned char *at,const unsigned char *expect,const unsigned char *put) {
    DWORD old=0,restored=0;
    if(memcmp(at,expect,4) || !VirtualProtect(at,4,PAGE_EXECUTE_READWRITE,&old))return false;
    memcpy(at,put,4);
    VirtualProtect(at,4,old,&restored);
    FlushInstructionCache(GetCurrentProcess(),at,4);
    return true;
}
inline bool write8(unsigned char *at,const unsigned char *expect,const unsigned char *put) {
    void *want,*value;memcpy(&want,expect,8);memcpy(&value,put,8);
    DWORD old=0,restored=0;
    if(!VirtualProtect(at,8,PAGE_READWRITE,&old))return false;
    const bool ok=InterlockedCompareExchangePointer(reinterpret_cast<void *volatile *>(at),value,want)==want;
    VirtualProtect(at,8,old,&restored);
    return ok;
}
inline bool apply_one(const Entry &e,bool on,int (*unhook)(int),int (*rehook)(int)) {
    const unsigned char *expect=on?e.before:e.after,*put=on?e.after:e.before;
    switch(e.kind) {
    case kCode16:return write16(e.at,expect,put);
    case kRel32:return write4(e.at,expect,put);
    case kPointer:return write8(cell(e.at),expect,put);   // compat1211-27: the slot, or the cell of a later layer of ours
    case kLayout: {
        if(on) {const int r=rehook?rehook(e.handle):-1;return r>=0 || r==-2;}   // done / active / pending again / never active (refused, yielded)
        const int r=unhook?unhook(e.handle):-1;return r==0 || r==1 || r==-2;   // removed / bypassed / already inactive
    }
    default:return true;
    }
}
struct Replay {unsigned done=0;unsigned failed_at=0;bool ok=true;};
// on=false: take the row's hooks out (reverse order); on=true: put them back (forward). A failure undoes this replay's own writes.
inline Replay replay(unsigned row,bool on,int (*unhook)(int),int (*rehook)(int)) {
    Replay r;
    if(row>=kRows || spoiled[row]) {r.ok=false;return r;}
    AcquireSRWLockExclusive(&lock);
    unsigned list[kMax];unsigned n=0;
    for(unsigned i=0;i<count;++i)if(entries[i].row==row && entries[i].kind!=kDead)list[n++]=i;
    for(unsigned k=0;k<n && r.ok;++k) {
        const unsigned i=on?list[k]:list[n-1-k];
        if(apply_one(entries[i],on,unhook,rehook))++r.done;
        else {r.ok=false;r.failed_at=i;}
    }
    if(!r.ok)   // put back what this replay already changed, newest first
        for(unsigned k=r.done;k>0;--k) {
            const unsigned i=on?list[k-1]:list[n-k];
            apply_one(entries[i],!on,unhook,rehook);
        }
    ReleaseSRWLockExclusive(&lock);
    return r;
}
}   // namespace patch_journal
