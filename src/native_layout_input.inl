// Keyboard block while a mod text / number field has the focus (user 2026-12-09 ui1209-19/24/26 「숫자입력기나 검색기 누르면 키보드 입력할때
// 게임 원본에 입력하는거 막아달라」「백스페이스도 작동해서 뒤로가고」「게임 단축키 같은거 다 막아야지」). One state for every module
// (Convenience search fields and 위임 window, the scenario editor's text fields): input_block(owner, on). While any owner holds it the
// game gets no key at all, on every path it reads keys:
//  * window messages: WM_KEYDOWN .. WM_SYSDEADCHAR never reach the game's procedure (subscribers still see them first, to type);
//  * thread key state: GetKeyState (the game imports it) reads the key as up (SetKeyboardState on every key message);
//  * bound actions "pressed": 3F62D0(mode, action) answers 0. Every pressed / released test of the key binding table goes through it
//    (3F6150 decide, 3F6230 cancel, the map shortcuts 44F590, the camera poll 17250);
//  * bound actions "held": 3F64F0 (window-message key array, codes below 0x100) answers "not held" at its only call 3F6704 (inside
//    3F6610); mouse codes 0x101..0x104 stay. Moved here from the scenario editor DLL (v6) so one module owns it.
// DirectInput keys are dropped by the owner of the DirectInput filter (Convenience briefing_overlay) when input_blocked() is set.
// Never sticks: an owner's hold ends with input_block(owner,0) and after kLease ms without a refresh (owners that hold for a long time
// refresh by calling again). Losing the focus only clears the key state (local473).
namespace layout {
static const unsigned kInputOwners=8;
static const ULONGLONG kLease=10ull*60*1000;
struct InputOwner {char name[24];ULONGLONG until;};
static InputOwner input_owners[kInputOwners];
static SRWLOCK input_lock=SRWLOCK_INIT;
static volatile LONG input_on;   // owners holding (cache read by the hooks and the window procedure)
static volatile LONG input_drop_msg,input_drop_held,input_drop_pressed;
static void input_recount_locked(ULONGLONG now) {
    LONG n=0;
    for(InputOwner &o:input_owners)if(o.name[0]) {if(o.until<now)o.name[0]=0;else ++n;}
    InterlockedExchange(&input_on,n);
}
static void input_report() {   // drops per path since the last report (one line when the block ends)
    const LONG m=InterlockedExchange(&input_drop_msg,0),h=InterlockedExchange(&input_drop_held,0),p=InterlockedExchange(&input_drop_pressed,0);
    if(m || h || p)emit("layout_input_drops",static_cast<unsigned>(m),static_cast<unsigned>(h),static_cast<unsigned>(p));
}
static void register_input_hooks();
static int api_input_block(const char *owner,int on) {
    if(!owner || !*owner || strlen(owner)>=sizeof(input_owners[0].name))return -1;
    if(on)register_input_hooks();   // the two reader hooks are registered on the first block (no block used = no hook)
    const ULONGLONG now=GetTickCount64();
    AcquireSRWLockExclusive(&input_lock);
    InputOwner *slot=nullptr,*free_slot=nullptr;
    for(InputOwner &o:input_owners) {if(o.name[0] && !strcmp(o.name,owner))slot=&o;else if(!o.name[0] && !free_slot)free_slot=&o;}
    const LONG before=input_on;
    if(on) {
        if(!slot && free_slot){slot=free_slot;strcpy_s(slot->name,owner);}
        if(slot)slot->until=now+kLease;
    } else if(slot)slot->name[0]=0;
    input_recount_locked(now);
    const LONG after=input_on;
    ReleaseSRWLockExclusive(&input_lock);
    if(!before!=!after)emit("layout_input_block",after?1u:0u,static_cast<unsigned>(after),hash32(owner));
    if(before && !after)input_report();
    return static_cast<int>(after);
}
static bool input_blocked() {
    if(!InterlockedCompareExchange(&input_on,0,0))return false;
    const ULONGLONG now=GetTickCount64();
    AcquireSRWLockShared(&input_lock);bool expired=false;
    for(const InputOwner &o:input_owners)if(o.name[0] && o.until<now)expired=true;
    ReleaseSRWLockShared(&input_lock);
    if(expired) {AcquireSRWLockExclusive(&input_lock);input_recount_locked(now);ReleaseSRWLockExclusive(&input_lock);input_report();}
    return InterlockedCompareExchange(&input_on,0,0)!=0;
}
static int api_input_blocked() {return input_blocked()?1:0;}
// local473 (user 「여기 입력기에서는 여전히 게임에 줌인줌아웃 화면이동이런게 다되잖아」): the game window losing the focus (the Korean IME
// sends WM_ACTIVATEAPP 0 / WM_KILLFOCUS while composing) no longer drops the owners: local472 lost the 위임 window's block that way and
// the window only asks again when its state changes. Only the thread key state is cleared (no key stays down); the owners end with
// input_block(owner,0) or the lease.
static void input_focus_lost(unsigned why) {
    if(!InterlockedCompareExchange(&input_on,0,0))return;
    BYTE keys[256]={};SetKeyboardState(keys);
    emit("layout_input_focus_lost",why,static_cast<unsigned>(InterlockedCompareExchange(&input_on,0,0)),0);
}
// baseid-133 (user 2026-12-19 「ㅆ ㅃ ㅉ ㄸ ㄲ 이런게 입력이 안되네?」): Shift stays down in the thread key state, the Korean IME and ToUnicode read
// it for the next key. The game reads Shift only to flag the mouse messages it makes of Enter / Esc / Backspace (579AE0), and those keys
// never reach it here. The toggle bit (Caps Lock) stays too: only "down" is cleared.
static bool input_keep_down(WPARAM key) {return key==VK_SHIFT || key==VK_LSHIFT || key==VK_RSHIFT;}
// window procedure (layout_wndproc): true = the game procedure must not get this message
static bool input_eat(UINT message,WPARAM wparam) {
    if(message==WM_KILLFOCUS || (message==WM_ACTIVATEAPP && !wparam)) {input_focus_lost(message);return false;}
    if(message<WM_KEYFIRST || message>WM_SYSDEADCHAR || !input_blocked())return false;
    if(message==WM_KEYDOWN || message==WM_KEYUP || message==WM_SYSKEYDOWN || message==WM_SYSKEYUP) {
        BYTE keys[256];
        if(wparam<256 && !input_keep_down(wparam) && GetKeyboardState(keys) && (keys[wparam]&0x80)){keys[wparam]&=0x7F;SetKeyboardState(keys);}
    }
    InterlockedIncrement(&input_drop_msg);
    return true;
}
// ---- the two key readers ----
using KeyHeldFn=bool(__fastcall *)(void *,unsigned);
using KeyPressedFn=unsigned long long(__fastcall *)(int,unsigned);
static void *volatile next_key_held;
static void *input_pressed_trampoline;
static bool __fastcall key_held_hook(void *input,unsigned code) {
    COST_SCOPE("layout_key_held");
    if(code<0x100 && input_blocked()){InterlockedIncrement(&input_drop_held);return false;}
    return reinterpret_cast<KeyHeldFn>(next_key_held)(input,code);
}
static unsigned long long __fastcall key_pressed_hook(int mode,unsigned action) {
    COST_SCOPE("layout_key_pressed");
    if(input_blocked()){InterlockedIncrement(&input_drop_pressed);return 0;}
    return reinterpret_cast<KeyPressedFn>(input_pressed_trampoline)(mode,action);
}
static volatile LONG input_registered;
static const uint8_t kPressedExpect[8]={0x40,0x55,0x41,0x56,0x48,0x83,0xEC,0x38};   // push rbp; push r14; sub rsp,38h
static void register_input_hooks() {
    if(!image || InterlockedCompareExchange(&input_registered,1,0)!=0)return;
    const uint32_t held_site=GA(GA_3F6704),held_target=GA(GA_3F64F0),pressed=GA(GA_3F62D0);
    int held=-1,press=-1;
    if(held_site && held_target) {
        next_key_held=image+held_target;
        held=add_hook("layout_input",kCall,held_site,held_target,reinterpret_cast<void *>(&key_held_hook),const_cast<void **>(&next_key_held),
            LAYOUT_CHAIN_OK,0,nullptr,nullptr,nullptr);
    }
    if(pressed && image_size>pressed+16 && !ga::mcmp_at(image,pressed,kPressedExpect,sizeof(kPressedExpect))) {
        if(Bytes *t=pool_alloc(32)) {   // displaced prologue + absolute jump back (built before the entry is patched)
            memcpy(t,kPressedExpect,sizeof(kPressedExpect));
            t[8]=0xFF;t[9]=0x25;memset(t+10,0,4);
            *reinterpret_cast<void **>(t+14)=image+pressed+sizeof(kPressedExpect);
            FlushInstructionCache(GetCurrentProcess(),t,32);
            input_pressed_trampoline=t;
            press=add_hook("layout_input_pressed",kBlock,pressed,0,reinterpret_cast<void *>(&key_pressed_hook),nullptr,
                LAYOUT_REFUSE_IF_FOREIGN,sizeof(kPressedExpect),kPressedExpect,nullptr,nullptr);
        }
    }
    emit("layout_input_registered",static_cast<unsigned>(held),static_cast<unsigned>(press),0);
}
}
