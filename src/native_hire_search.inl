// [game_flow] hire_editor (hire1217): the typed word of the 「개성 고르기」 window's search field. The way of 무장 찾기 (native_officer_filter.inl
// field::), one field only: the game window's thread takes the keys while the field has the focus and the title frame reads the word by
// revision. Esc ends typing and goes on to the list; Enter ends typing only; a click elsewhere ends typing.
namespace hire_search {
static SRWLOCK lock=SRWLOCK_INIT;
static std::wstring word_,comp;static int rect[4];   // rect = the field on the 1920x1080 design screen
static volatile LONG live,focused,want,revision,subscribed;
static wchar_t expect;static WPARAM up_vk;static ULONGLONG up_at;
namespace ime {
using GetFn=HIMC(WINAPI *)(HWND);using PutFn=BOOL(WINAPI *)(HWND,HIMC);using StringFn=LONG(WINAPI *)(HIMC,DWORD,LPVOID,DWORD);
using AssocFn=HIMC(WINAPI *)(HWND,HIMC);using AssocExFn=BOOL(WINAPI *)(HWND,HIMC,DWORD);
static GetFn get;static PutFn put;static StringFn string;static AssocFn assoc;static AssocExFn assoc_ex;
static bool tried,ready,attached;static HIMC prior;static HWND window;
static bool load() {
    if(tried)return ready;
    tried=true;
    HMODULE dll=GetModuleHandleW(L"imm32.dll");
    if(!dll)dll=LoadLibraryExW(L"imm32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(dll) {
        get=reinterpret_cast<GetFn>(GetProcAddress(dll,"ImmGetContext"));put=reinterpret_cast<PutFn>(GetProcAddress(dll,"ImmReleaseContext"));
        string=reinterpret_cast<StringFn>(GetProcAddress(dll,"ImmGetCompositionStringW"));assoc=reinterpret_cast<AssocFn>(GetProcAddress(dll,"ImmAssociateContext"));
        assoc_ex=reinterpret_cast<AssocExFn>(GetProcAddress(dll,"ImmAssociateContextEx"));
    }
    ready=get && put && string && assoc && assoc_ex;
    return ready;
}
static void attach(HWND h) {if(attached || !load())return;prior=assoc(h,nullptr);assoc_ex(h,nullptr,IACE_DEFAULT);window=h;attached=true;}
static void detach() {if(!attached)return;assoc(window,prior);attached=false;prior=nullptr;}
static std::wstring read(HWND h,DWORD kind) {
    std::wstring s;if(!ready)return s;
    HIMC c=get(h);if(!c)return s;
    const LONG bytes=string(c,kind,nullptr,0);
    if(bytes>0 && bytes<512) {s.resize(static_cast<size_t>(bytes)/2);string(c,kind,&s[0],static_cast<DWORD>(bytes));}
    put(h,c);return s;
}
}
static void set_comp(const std::wstring &t) {AcquireSRWLockExclusive(&lock);comp=t;ReleaseSRWLockExclusive(&lock);InterlockedIncrement(&revision);}
static void put_char(wchar_t c) {
    AcquireSRWLockExclusive(&lock);if(c>=32 && c!=127 && word_.size()<24)word_.push_back(c);ReleaseSRWLockExclusive(&lock);InterlockedIncrement(&revision);
}
static void back_char() {AcquireSRWLockExclusive(&lock);if(!word_.empty())word_.pop_back();ReleaseSRWLockExclusive(&lock);InterlockedIncrement(&revision);}
static void focus_on(HWND h) {ime::attach(h);expect=0;InterlockedExchange(&focused,1);set_comp(L"");briefing_overlay::hold_keys_by(1,true);}
static void focus_off(WPARAM until_up=0) {   // until_up: the key that ended typing stays with us until it comes up
    ime::detach();
    const bool had=InterlockedExchange(&focused,0)!=0;
    if(had)set_comp(L"");
    if(had && until_up) {up_vk=until_up;up_at=GetTickCount64()+400;}
    else if(had || up_vk) {up_vk=0;briefing_overlay::hold_keys_by(1,false);}
}
// hire1217-16: a press in the list's 확률 column (x only, design screen). The list itself still ticks the row under it; the picker sees which
// row changed, puts the tick back and opens the number pad for that trait.
static volatile LONG col0,col1;static volatile LONG64 col_click;
static bool on_field(HWND h,LPARAM lp,bool press) {
    RECT c{};if(!GetClientRect(h,&c) || c.bottom<=0)return false;
    const double sc=c.bottom/1080.0,ox=(c.right-1920.0*sc)/2.0;
    const int x=static_cast<int>((static_cast<short>(LOWORD(lp))-ox)/sc),y=static_cast<int>(static_cast<short>(HIWORD(lp))/sc);
    if(press)InterlockedExchange64(&col_click,x>=InterlockedCompareExchange(&col0,0,0) && x<InterlockedCompareExchange(&col1,0,0)?static_cast<LONG64>(GetTickCount64()):0);
    AcquireSRWLockShared(&lock);
    const bool in=rect[2]>0 && x>=rect[0] && y>=rect[1] && x<rect[0]+rect[2] && y<rect[1]+rect[3];
    ReleaseSRWLockShared(&lock);
    return in;
}
static int inner(HWND h,unsigned m,WPARAM wp,LPARAM lp) {
    if(const LONG w=InterlockedExchange(&want,0)) {if(w>0)focus_on(h);else focus_off();}
    if(up_vk) {
        const bool up=m==WM_KEYUP && wp==up_vk;
        if(up || GetTickCount64()>up_at) {up_vk=0;briefing_overlay::hold_keys_by(1,false);}
        if(up || ((m==WM_KEYDOWN || m==WM_CHAR) && wp==VK_RETURN))return 1;
    }
    if(!InterlockedCompareExchange(&live,0,0)) {if(InterlockedCompareExchange(&focused,0,0))focus_off();return 0;}
    if((m==WM_LBUTTONDOWN || m==WM_LBUTTONDBLCLK || m==WM_LBUTTONUP) && on_field(h,lp,m!=WM_LBUTTONUP || InterlockedCompareExchange64(&col_click,0,0)!=0)) {
        if(m!=WM_LBUTTONUP && !InterlockedCompareExchange(&focused,0,0))focus_on(h);
        return 1;
    }
    if(!InterlockedCompareExchange(&focused,0,0))return 0;
    switch(m) {
    case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:case WM_RBUTTONDOWN:case WM_KILLFOCUS:focus_off();return 0;
    case WM_ACTIVATEAPP:if(!wp)focus_off();return 0;
    case WM_KEYDOWN:
        if(wp==VK_ESCAPE) {focus_off();return 0;}
        if(wp==VK_RETURN) {focus_off(wp);return 1;}
        if(wp==VK_BACK) {back_char();return 1;}
        if(wp!=VK_PROCESSKEY) {   // the game's message loop may not translate keys
            BYTE keys[256];wchar_t out[4]={};
            if(GetKeyboardState(keys) && ToUnicode(static_cast<UINT>(wp),static_cast<UINT>((lp>>16)&255),keys,out,4,4)==1 && out[0]>=32 && out[0]!=127) {
                put_char(out[0]);expect=out[0];
            }
        }
        return 1;
    case WM_KEYUP:case WM_SYSKEYDOWN:case WM_SYSKEYUP:case WM_SYSCHAR:case WM_DEADCHAR:return 1;
    case WM_CHAR:
        if(static_cast<wchar_t>(wp)==expect)expect=0;else put_char(static_cast<wchar_t>(wp));
        return 1;
    case WM_IME_COMPOSITION:
        if(lp&GCS_RESULTSTR) {for(wchar_t c:ime::read(h,GCS_RESULTSTR))put_char(c);set_comp(L"");}
        if(lp&GCS_COMPSTR)set_comp(ime::read(h,GCS_COMPSTR));
        return 1;
    case WM_IME_ENDCOMPOSITION:set_comp(L"");return 1;
    case WM_IME_STARTCOMPOSITION:case WM_IME_CHAR:return 1;
    default:return 0;
    }
}
static int __cdecl proc(void *h,unsigned m,uintptr_t wp,intptr_t lp,void *) {
    __try {return inner(static_cast<HWND>(h),m,static_cast<WPARAM>(wp),static_cast<LPARAM>(lp));}
    __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&focused,0);up_vk=0;briefing_overlay::hold_keys_by(1,false);return 0;}
}
static void clear() {AcquireSRWLockExclusive(&lock);word_.clear();comp.clear();ReleaseSRWLockExclusive(&lock);InterlockedIncrement(&revision);}
static void start() {   // UI thread; the field has the focus as soon as the list opens
    const San14LayoutApiV1 *api=layout_client::get();if(!api)return;
    if(!InterlockedCompareExchange(&subscribed,0,0) && api->wndproc_subscribe(&proc,nullptr)>=0)InterlockedExchange(&subscribed,1);
    HWND fg=GetForegroundWindow();DWORD pid=0;if(fg)GetWindowThreadProcessId(fg,&pid);
    if(fg && pid==GetCurrentProcessId())api->wndproc_bind(GetAncestor(fg,GA_ROOT));
    AcquireSRWLockExclusive(&lock);memset(rect,0,sizeof(rect));ReleaseSRWLockExclusive(&lock);
    InterlockedExchange(&col0,0);InterlockedExchange(&col1,0);InterlockedExchange64(&col_click,0);
    clear();InterlockedExchange(&live,1);InterlockedExchange(&want,1);
}
static void stop() {InterlockedExchange(&live,0);InterlockedExchange(&want,-1);drawn_field::clear(drawn_field::SPick);}
}
