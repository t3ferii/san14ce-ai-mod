// indep1222-3: a refused feature takes back its own Layout registrations only (layout_client::current_mark / rollback_to, used by
// split_pointer_refused and the optional features' publish). The split-module fixture patches directly, so this runs the client itself.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#define SPLIT_BASE
#define NO_RUNTIME_LOG
typedef unsigned char *Obj;
static Obj image;
static void log_event(const char *,unsigned=0,unsigned=0,unsigned=0) {}
#include "../src/native_layout_client.inl"
static int checks,failures;
static void ok(bool v,const char *what) {++checks;if(!v) {++failures;std::printf("FAIL %s\n",what);}}
static bool live[64];static int made;
static int hook_vtable(const char *,uint32_t,uint32_t,void *,void **,uint32_t) {live[++made]=true;return made;}
static int unhook(int h) {live[h]=false;return 1;}
static int one() {static int slot;for(unsigned i=0;i<layout_row_count;++i)if(layout_rows[i].kind==LR_VT)return layout_client::vt(layout_rows[i].rva,&slot,nullptr);return 0;}
int main() {
    static unsigned char memory[16];image=memory;
    ok(!layout_client::get() && one()==0 && layout_client::current_mark()==0,"no Layout: nothing registers");
    static San14LayoutApiV1 api={};api.size=sizeof(api);api.version=san14_layout_abi;api.hook_vtable=&hook_vtable;api.unhook=&unhook;layout_client::found=&api;
    const int a1=one(),a2=one();const unsigned mark=layout_client::current_mark();
    int b1,b2;{patch_journal::Scope scope(3);b1=one();b2=one();}
    ok(patch_journal::size(3).layout==2,"the refused feature's journal row holds its two hooks");
    ok(a1==1 && a2==2 && b1==3 && b2==4 && mark==2,"two features, two hooks each");
    int other=0;HANDLE t=CreateThread(nullptr,0,[](LPVOID p)->DWORD {*static_cast<int *>(p)=one();return 0;},&other,0,nullptr);
    WaitForSingleObject(t,INFINITE);CloseHandle(t);
    layout_client::rollback_to(mark);
    ok(live[a1] && live[a2],"the feature registered before stays");
    ok(!live[b1] && !live[b2] && patch_journal::size(3).layout==0,"the refused feature's hooks are taken back, out of its journal row too");
    ok(other==5 && live[other] && layout_client::current_mark()==3,"another thread's registration stays and moves down");
    const int c=one();ok(live[c] && layout_client::current_mark()==4,"the next feature registers after it");
    layout_client::rollback_to(4);ok(live[c] && live[a1],"nothing after the mark: nothing taken back");
    layout_client::cancel_all();ok(!live[a1] && !live[a2] && !live[c],"a whole roll-back takes every registration back");
    if(!failures)std::printf("{\"status\":\"layout_rollback_fixture_passed\",\"checks\":%d}\n",checks);
    return failures?1:0;
}
