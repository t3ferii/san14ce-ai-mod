// SAN14_Layout.dll owner of the shared Present hook (IDXGISwapChain vt[8], IDXGISwapChain1 vt[22]) and of the
// game-window subclass (user 2026-11-05; moved from SAN14_Convenience.dll). Other modules subscribe.
// Present slots follow the C-2 chain policy: whatever module already hooked the slot (for example the fog
// mod) stays in the chain as `next`. The DLL is pinned, so slots are never restored at unload.
namespace layout {
struct Sub {void *fn;void *ctx;};
static const unsigned kMaxSubs=8;
static Sub overlay_subs[kMaxSubs],wnd_subs[kMaxSubs];
static volatile LONG overlay_count,wnd_count;
static SRWLOCK sub_lock=SRWLOCK_INIT;
static int subscribe(Sub *subs,volatile LONG *count,void *fn,void *ctx) {
    if(!fn)return -1;
    int result;
    AcquireSRWLockExclusive(&sub_lock);
    LONG n=*count;result=-1;
    for(LONG i=0;i<n;++i)if(subs[i].fn==fn && subs[i].ctx==ctx)result=static_cast<int>(i);
    if(result<0) {
        if(n>=static_cast<LONG>(kMaxSubs))result=-3;
        else {
            subs[n].fn=fn;subs[n].ctx=ctx;MemoryBarrier();   // entry is complete before it is counted
            InterlockedExchange(count,n+1);result=static_cast<int>(n);
        }
    }
    ReleaseSRWLockExclusive(&sub_lock);
    return result;
}
// ---- Present ----
static const UINT kPresentTest=0x00000001u;   // DXGI_PRESENT_TEST
static void *volatile present_next;
static void *volatile present1_next;
static void run_overlays(void *chain,UINT flags) {
    if(flags&kPresentTest)return;
    LONG n=InterlockedCompareExchange(&overlay_count,0,0);
    for(LONG i=0;i<n;++i)reinterpret_cast<void (*)(void *,void *)>(overlay_subs[i].fn)(chain,overlay_subs[i].ctx);
}
static HRESULT STDMETHODCALLTYPE present_hook(void *chain,UINT sync,UINT flags) {
    COST_SCOPE("layout_present_hook");
    run_overlays(chain,flags);
    return reinterpret_cast<HRESULT (STDMETHODCALLTYPE *)(void *,UINT,UINT)>(present_next)(chain,sync,flags);
}
static HRESULT STDMETHODCALLTYPE present1_hook(void *chain,UINT sync,UINT flags,const void *parameters) {
    COST_SCOPE("layout_present1_hook");
    run_overlays(chain,flags);
    return reinterpret_cast<HRESULT (STDMETHODCALLTYPE *)(void *,UINT,UINT,const void *)>(present1_next)(chain,sync,flags,parameters);
}
static void install_present_tables(void **table,void **table1) {
    // next is written by the manager before the slot can reach the hook.
    hook_abs_slot("layout_present",&table[8],reinterpret_cast<void *>(&present_hook),const_cast<void **>(&present_next),LAYOUT_CHAIN_OK,L"dxgi.dll");
    if(table1)hook_abs_slot("layout_present1",&table1[22],reinterpret_cast<void *>(&present1_hook),const_cast<void **>(&present1_next),LAYOUT_CHAIN_OK,L"dxgi.dll");
}
static volatile LONG present_attempted;
// Review F-06: transient probe failures (d3d11.dll not loaded yet, probe window/device creation) re-arm the one-shot after an interval, at most
// kPresentRetries times; the retry is driven from the UI built callback (present_retry_tick) and from later overlay subscriptions. A hook
// that was registered (installed, chained or refused by the manager) is final and never retried.
static const LONG kPresentRetries=8;
static const ULONGLONG kPresentRetryMs=2000;
static volatile LONG present_retries;
static ULONGLONG present_retry_at;
static const unsigned kNoSwapChain=5;   // retry stage: the game has no swap chain yet (a slow start, not a failure)
#ifdef LAYOUT_FIXTURE
static int fixture_present_fail;   // fixture seam: >0 = the next probes fail transiently
#endif
#ifdef LAYOUT_FIXTURE
static void **fixture_table,**fixture_table1;
#endif
// compat1211 (user 2026-12-11 「sam14 모드만 설치」, crash dumps 12:25/12:31): no probe swap chain any more. Creating a 64x64 probe
// device made the Steam overlay (gameoverlayrenderer64) take the Present slot of that moment as its own original; with the sam14
// Chat/Fog Present hooks already on the slot this closed a ring Chat -> FogTrial -> overlay -> dxgi -> Chat (4,936 rounds, 0xC00000FD;
// San14Library modder/hooks.md 8). The vtables now come from the game's own swap chain: the render device object variable 27DF718
// (stored by 94E8F0), +0x3080 = IDXGISwapChain (9571D0 calls GetBuffer/ResizeBuffers on it; 3F7xxx/57xxxx call Present vt+0x40).
// Not created yet (title still loading) = transient failure, re-armed by present_retry_tick like the old probe failures.
static void present_transient_failure(unsigned stage) {
    LONG n=InterlockedIncrement(&present_retries);
    if(n==30)fail_note::add("layout_present","not_connected stage=%u tries=30",stage);   // a minute or more without the game's swap chain
    if(n==kPresentRetries+1 && stage!=kNoSwapChain)fail_note::add("layout_present","gave_up stage=%u",stage);
    if(n<=kPresentRetries+1)emit("layout_present_retry",stage,static_cast<unsigned>(n),0);
    if(n>kPresentRetries && stage!=kNoSwapChain)return;   // bounded: stays attempted (permanent). Waiting for the game's swap chain never gives up
    present_retry_at=GetTickCount64()+kPresentRetryMs;
    InterlockedExchange(&present_attempted,0);
}
static IDXGISwapChain *game_swap_chain() {
    __try {
        auto device=*reinterpret_cast<unsigned char *const *>(reinterpret_cast<unsigned char *>(GetModuleHandleW(nullptr))+GA(GA_27DF718));
        if(!device)return nullptr;
        return *reinterpret_cast<IDXGISwapChain *const *>(device+0x3080);
    } __except(EXCEPTION_EXECUTE_HANDLER) {return nullptr;}
}
static void install_present_once() {
    if(InterlockedCompareExchange(&present_attempted,1,0)!=0)return;
#ifdef LAYOUT_FIXTURE
    if(fixture_present_fail>0) {--fixture_present_fail;present_transient_failure(9);return;}
    if(fixture_table) {install_present_tables(fixture_table,fixture_table1);return;}
#endif
    IDXGISwapChain *chain=game_swap_chain();
    if(!chain) {present_transient_failure(kNoSwapChain);return;}
    auto table=*reinterpret_cast<void ***>(chain);
    IDXGISwapChain1 *extended=nullptr;
    void **extra=nullptr;
    if(SUCCEEDED(chain->QueryInterface(__uuidof(IDXGISwapChain1),reinterpret_cast<void **>(&extended))) && extended) {
        extra=*reinterpret_cast<void ***>(extended);
    }
    install_present_tables(table,extra);
    if(extended)extended->Release();   // the game's own reference stays; only the QueryInterface reference is returned
    emit("layout_present_game_chain",extra?1u:0u,0,0);
}
// Cheap check on the UI thread: re-arms a transient Present failure once the interval passed while someone still wants the overlay.
static void present_retry_tick() {
    if(!present_retries || present_attempted || InterlockedCompareExchange(&overlay_count,0,0)<=0)return;
    if(GetTickCount64()<present_retry_at)return;
    install_present_once();
}
static void observe_now();   // native_layout_ui.inl
static int api_overlay_subscribe(void (*draw)(void *,void *),void *ctx) {
    int index=subscribe(overlay_subs,&overlay_count,reinterpret_cast<void *>(draw),ctx);
    if(index>=0) {
        install_present_once();
        observe_now();   // report1220-3: the built event drives the retry. Until v18.8 only diagnostic builds had it registered
    }
    return index;
}
// ---- window procedure ----
static HWND bound_window;
static WNDPROC previous_proc;
static bool input_eat(UINT message,WPARAM wparam);   // native_layout_input.inl
static LRESULT CALLBACK layout_wndproc(HWND hwnd,UINT message,WPARAM wparam,LPARAM lparam) {
    COST_SCOPE("layout_wndproc");
    LONG n=InterlockedCompareExchange(&wnd_count,0,0);
    for(LONG i=0;i<n;++i)
        if(reinterpret_cast<int (*)(void *,unsigned,uintptr_t,intptr_t,void *)>(wnd_subs[i].fn)(hwnd,message,wparam,static_cast<intptr_t>(lparam),wnd_subs[i].ctx)) {
            input_eat(message,wparam);   // a consumed key still clears the thread key state while the block is on
            return 0;
        }
    if(input_eat(message,wparam))return 0;   // native_layout_input.inl: no key reaches the game while a field has the focus
    WNDPROC previous=reinterpret_cast<WNDPROC>(InterlockedCompareExchangePointer(reinterpret_cast<void *volatile *>(&previous_proc),nullptr,nullptr));
    return previous?CallWindowProcW(previous,hwnd,message,wparam,lparam):DefWindowProcW(hwnd,message,wparam,lparam);
}
static int api_wndproc_subscribe(int (*proc)(void *,unsigned,uintptr_t,intptr_t,void *),void *ctx) {
    return subscribe(wnd_subs,&wnd_count,reinterpret_cast<void *>(proc),ctx);
}
// One subclass for the whole process; the previous procedure is always called last.
static int api_wndproc_bind(void *handle) {
    HWND hwnd=static_cast<HWND>(handle);
    if(!hwnd)return 0;
    if(bound_window==hwnd && previous_proc)return 1;
    if(bound_window && IsWindow(bound_window))return 0;
    auto previous=reinterpret_cast<WNDPROC>(GetWindowLongPtrW(hwnd,GWLP_WNDPROC));
    if(!previous || previous==&layout_wndproc)return 0;
    InterlockedExchangePointer(reinterpret_cast<void *volatile *>(&previous_proc),reinterpret_cast<void *>(previous));
    SetLastError(0);
    LONG_PTR result=SetWindowLongPtrW(hwnd,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(&layout_wndproc));
    if(!result && GetLastError()) {previous_proc=nullptr;return 0;}
    InterlockedExchangePointer(reinterpret_cast<void *volatile *>(&previous_proc),reinterpret_cast<void *>(result));
    bound_window=hwnd;
    emit("layout_wndproc_bound",1,0,0);
    return 1;
}
}
