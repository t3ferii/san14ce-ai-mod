// Loads two real fixture DLLs against a synthetic image, never the live game.
#include "../src/split_module_api.h"
#undef SPLIT_MODULE_FIXTURE
#define TACTICS_FIXTURE
#include "../src/native_adapter.cpp"
#define CCZ_GUARD_FIXTURE
#include "../src/native_ccz_bridge.inl"
#undef CCZ_GUARD_FIXTURE
// Exercise the actual speed frame wrapper through simulated native functions.
static Obj __fastcall mock_speed_manager();
static Obj __fastcall mock_speed_settings();
static int __fastcall mock_native_speed(Obj);
static void __fastcall mock_speed_frame(Obj);
static bool callsite_capture_active;
static void *callsite_capture_function(unsigned);
static void *fixture_function(unsigned rva) {
    if(callsite_capture_active)if(void *function=callsite_capture_function(rva))return function;
    switch(rva) {
        case 0x11040:return reinterpret_cast<void *>(&mock_speed_manager);
        case 0x3EC1A0:return reinterpret_cast<void *>(&mock_speed_settings);
        case 0x3EC3A0:return reinterpret_cast<void *>(&mock_native_speed);
        case 0x44DEE0:return reinterpret_cast<void *>(&mock_speed_frame);
        default:return nullptr;
    }
}
static unsigned speed_skip_logs,speed_log_reason,speed_log_delta;
static void speed_fixture_log(const char *kind,unsigned reason=0,unsigned delta=0,unsigned=0) {
    if(!strcmp(kind,"speed_second_skip")) {++speed_skip_logs;speed_log_reason=reason;speed_log_delta=delta;}
}
#pragma push_macro("log_event")
#undef log_event
#define log_event(...) speed_fixture_log(__VA_ARGS__)
#include "../src/native_speed_buttons.inl"
#pragma pop_macro("log_event")
#include "../src/split_module_api.h"
static const unsigned kFreeBit=1u<<11;   // SAN14SplitFixtureFeatures: domestic_free (bit 12 = ccz_sprites)
static unsigned checks;
static void check(bool value,const char *label) {++checks;if(!value){fprintf(stderr,"%s\n",label);exit(1);}}
static Obj speed_state_manager;
static unsigned speed_calls,speed_action;
static unsigned long long speed_pending_change;
static int speed_native=2;
static Obj __fastcall mock_speed_manager() {return speed_state_manager;}
static Obj __fastcall mock_speed_settings() {return nullptr;}
static int __fastcall mock_native_speed(Obj) {return speed_native;}
static void __fastcall mock_speed_frame(Obj speed_progress) {
    ++speed_calls;
    if(speed_calls!=1)return;
    if(speed_action==1 || speed_action==2) // pop/push both enqueue in manager+30
        *reinterpret_cast<unsigned long long *>(speed_state_manager+0x30)+=speed_pending_change;
    if(speed_action==3)*reinterpret_cast<Obj *>(pointer(speed_state_manager,0x20)+8)=nullptr;
    if(speed_action==4)*reinterpret_cast<unsigned long long *>(speed_state_manager+0x10)=0;
    if(speed_action==5)*reinterpret_cast<unsigned long long *>(speed_state_manager+0x30)-=1;
    if(speed_action==6)*reinterpret_cast<unsigned *>(speed_progress+0x484)=1;
    if(speed_action==7)speed_buttons::mode=0;
    if(speed_action==8)enabled=0;
    if(speed_action==9)speed_native=1;
    if(speed_action==10) { // 571EF0 yield: next 570840 update drains the queue before resuming.
        *reinterpret_cast<unsigned long long *>(speed_state_manager+0x30)=0;
        *reinterpret_cast<unsigned long long *>(speed_state_manager+0x30)+=1; // resumed frame queues pop
    }
}
static void speed_second_start_tests() {
    // User/Claude 2026-10-28: idle after a queued turn-end pop must not
    // restart CProgressState. 110E0 Obj(), 12540 +30 queue increment and
    // 570840's four-slot state+50 pool are verified in verify_speed_buttons.py.
    alignas(8) unsigned char state[0x50]={},speed_progress[0x500]={};
    Obj stack[2]={nullptr,speed_progress};speed_state_manager=state;
    const int saved_interval=*reinterpret_cast<int *>(image+speed_buttons::kInterval);
    const LONG saved_enabled=enabled;
    auto reset=[&](unsigned action,LONG mode=2) {
        memset(speed_progress,0,sizeof(speed_progress));stack[1]=speed_progress;
        *reinterpret_cast<unsigned long long *>(state+0x10)=2;
        *reinterpret_cast<Obj *>(state+0x20)=reinterpret_cast<Obj>(stack);
        *reinterpret_cast<unsigned long long *>(state+0x30)=0;
        *reinterpret_cast<int *>(image+speed_buttons::kInterval)=2;
        speed_buttons::mode=mode;speed_buttons::accumulator=0;
        speed_calls=0;speed_action=action;speed_pending_change=1;speed_native=2;enabled=1;
    };
    speed_buttons::second_skips[0]=speed_buttons::second_skips[1]=0;
    speed_buttons::second_skip_last=0;speed_skip_logs=0;
    for(LONG mode:{1L,2L}) {
        reset(1,mode);speed_buttons::frame(speed_progress);
        check(speed_calls==1,"queued turn-end pop blocks second native frame at x4 and x8");
        check(speed_buttons::accumulator==1.0,"pop skip keeps unused accumulator credit");
    }
    check(speed_skip_logs==1 && speed_log_reason==1 && speed_log_delta==1,"same pending skip reason logs once, with delta one");
    reset(2);speed_buttons::frame(speed_progress);
    check(speed_calls==1 && speed_buttons::accumulator==1.0,"queued push also blocks second frame and keeps credit");
    check(speed_buttons::second_skips[0]==3,"pending skip counter includes repeated pop and push");
    reset(0);speed_buttons::frame(speed_progress);
    // Claude review 2026-10-28 supersedes the old nonempty-queue allowance:
    // only an empty queue plus actual stack top may retain the second start.
    check(speed_calls==2 && speed_buttons::accumulator==0.0,"empty queue and actual stack top retain second start");
    check(speed_skip_logs==1 && speed_buttons::second_skip_last==0,"normal frame resets diagnostic reason without a skip log");
    reset(3);speed_buttons::frame(speed_progress);
    check(speed_calls==1 && speed_buttons::accumulator==1.0,"progress below stack top skips second start and keeps credit");
    check(speed_log_reason==2 && speed_log_delta==0 && speed_skip_logs==2,"top change logs its distinct reason");
    reset(4);speed_buttons::frame(speed_progress);
    check(speed_calls==1 && speed_buttons::second_skips[1]==2,"empty stack skips safely without count underflow");
    reset(1);speed_pending_change=1ull<<32;speed_buttons::frame(speed_progress);
    check(speed_calls==1 && speed_buttons::accumulator==1.0,"pending comparison uses all 64 bits");
    reset(5);*reinterpret_cast<unsigned long long *>(state+0x30)=2;speed_buttons::frame(speed_progress);
    check(speed_calls==1 && speed_buttons::accumulator==1.0,"decreased but still nonzero pending count blocks second start");
    // Carry the skipped credit into a lower-rate next frame (4/8 interval).
    speed_calls=0;speed_action=0;speed_buttons::mode=1;
    *reinterpret_cast<int *>(image+speed_buttons::kInterval)=8;
    speed_buttons::frame(speed_progress);
    check(speed_calls==1 && speed_buttons::accumulator==0.5,"skipped credit remains usable on the next frame");
    for(LONG mode:{1L,2L}) {
        reset(10,mode);*reinterpret_cast<unsigned long long *>(state+0x30)=1;
        speed_buttons::frame(speed_progress);
        check(speed_calls==1 && speed_buttons::accumulator==1.0,"yield then queue drain 1->0 and resumed pop 0->1 blocks second start at x4/x8");
        check(speed_log_reason==3 && speed_log_delta==0,"equal before/after counts are diagnostic only and do not permit restart");
    }
    reset(0);*reinterpret_cast<unsigned long long *>(state+0x30)=1;
    speed_buttons::frame(speed_progress);
    check(speed_calls==1 && speed_buttons::accumulator==1.0,"another state's unchanged pending work defers acceleration once");
    *reinterpret_cast<unsigned long long *>(state+0x30)=0;speed_calls=0;
    speed_buttons::frame(speed_progress);
    check(speed_calls==2 && speed_buttons::accumulator==0.0,"second start resumes normally after other state's work drains");
    reset(5);*reinterpret_cast<unsigned long long *>(state+0x30)=1;speed_buttons::frame(speed_progress);
    check(speed_calls==2 && speed_buttons::accumulator==0.0,"drained queue permits second start even when before differs");
    for(unsigned action:{6u,7u,8u,9u}) {
        reset(action);speed_buttons::frame(speed_progress);
        check(speed_calls==1 && speed_buttons::accumulator==1.0,"existing idle/mode/enabled/native-speed condition still blocks second start");
    }
    reset(0);speed_buttons::mode=0;speed_buttons::frame(speed_progress);
    check(speed_calls==1 && speed_buttons::accumulator==0.0,"native mode remains one unchanged frame");
    *reinterpret_cast<int *>(image+speed_buttons::kInterval)=saved_interval;
    enabled=saved_enabled;speed_buttons::mode=0;speed_buttons::accumulator=0;
    speed_state_manager=nullptr;
}
static unsigned expert_population_calls;
static unsigned expert_power_calls;
static float __fastcall mock_expert_power(Obj army,Obj city,int parts,int kind) {
    check(army==image+32 && city==image+48 && parts==7 && kind==9,
          "native unit power gate preserves both pointers and both integer arguments");
    ++expert_power_calls;return 123.75f;
}
static void __fastcall mock_expert_population(Obj layout,Obj second,Obj third,Obj fourth) {
    check(!layout && second==image+32 && third==image+48 && fourth==image+64,
          "expert list trampoline preserves all four native arguments");
    ++expert_population_calls;
}
static const SplitFixtureApi *combat_fixture;
static uint64_t __fastcall mock_departure(Obj,Obj,Obj) {
    check(combat_fixture->scope()==1,"base departure wrapper shares combat DLL TLS scope");return 77;
}
static void seed_pointers() {
    auto put=[](unsigned slot,unsigned original){*reinterpret_cast<Obj *>(image+slot)=image+original;};
    put(terrain_trees::Slot,terrain_trees::UpdateRva);
    put(0x145B8D8,0x7E18E0);put(0x145B8C0,0x7DC200);
    put(0x1478268,0x896710);put(0x14751C8,0x87E3D0);put(0x1478280,0x87A690);
    put(0x13AF618,0x2FD830);put(0x13AF608,0x2583C0);
    put(0x13AF640,0x259B10);
    put(0x14AB2D0,0x2FD830);put(0x14AB2C0,0x8C6150);put(0x14AB2E8,0x8FD320);put(0x14AB548,0x8E1C70);put(0x14AB510,0x5CC120);
    for(auto slot:{0x1347518u,0x1346C98u,0x134E518u,0x134DF20u,0x1349E98u,0x134F918u})
        put(slot,slot==0x1347518?0x201C0:slot==0x1346C98?0x1F380:slot==0x134E518?0x69AB0:slot==0x134DF20?0x61C90:slot==0x1349E98?0x36E80:0x7B0B0);
    put(0x13542C0,0x8F810);   // CVariableGetPersonInfoNode (combat: ai_max_aggression)
    put(0x1350268,0x7EBA0);put(0x13547C8,0x92080);   // attack_recheck_fix nodes
    put(0x134B390,0x2DAB0);put(0x134CC78,0x54CE0);   // local167 front_hire / computer_trade nodes
    put(0x1349260,0x2AB90);put(0x1349F48,0x37210);put(0x134A000,0x3A200);   // stage 1 ai_build_control corps build nodes
    for(const auto &x:recruit_ui_links)put(x.slot,x.original);
    for(const auto &x:recruit_ai_links)put(x.slot,x.original);
    for(const auto &x:injury_links)put(x.slot,x.original);
    put(0x134C1D0,0x54250);put(0x134F708,0x3355A0);
    put(0x13E9A30,0x50DD30);put(0x13E9188,0x50BD20);put(0x13A9BF0,0x23AA60);
    put(0x1416690,0x90ACC0);put(0x1416518,0x87ABC0);
    put(0x141EF18,0x5A9950);put(0x141ED58,0x5BBA10);
    // 2026-10-23 user: adjacency preset buttons follow native row teardown.
    put(0x141ED88,0x5A9A60);put(0x141EDB0,0x649CD0);
    put(0x141BD18,0x5F3B10); // 2026-10-24: create registered preset nodes during native row init.
    put(0x142C748,0x660E20);put(0x142C780,0x661ED0);put(0x142C828,0x660F00);
    put(0x142C7B8,0x661470); // 2026-10-23: radio choices use list event 1.
    // User 2026-10-26: incoming diplomacy has its own compatibility boundary.
    for(const auto &s:diplomacy_intel::slots)put(s.rva,s.original);
    for(const auto &s:advisor_briefing::slots)put(s.rva,s.original);
}
static void chained_pointer_tests(HMODULE base) {
    (void)base;
    const unsigned slots[]={0x13AF640,0x13A9BF0}, originals[]={0x259B10,0x23AA60};
    for(unsigned i=0;i<2;++i) {
        auto slot=reinterpret_cast<void **>(image+slots[i]);void *foreign=image+originals[i]+0x10;
        *slot=foreign;
        check(!patch_pointer(slots[i],originals[i],image+0x100),"foreign owner rejects patch");
        check(*slot==foreign,"rejection preserves foreign owner");
        *slot=image+originals[i];
    }
}
static bool shared_slots_native() {
    return pointer(image,0x145B8D8)==image+0x7E18E0 && pointer(image,0x145B8C0)==image+0x7DC200 &&
           pointer(image,0x1478268)==image+0x896710 && pointer(image,0x14751C8)==image+0x87E3D0 && pointer(image,0x1478280)==image+0x87A690 &&
           pointer(image,0x13AF618)==image+0x2FD830 && pointer(image,0x13AF608)==image+0x2583C0 && pointer(image,0x13AF640)==image+0x259B10 &&
           image[0x2C2BA0]==0x40 && !memcmp(image+0x8E1D90,"\xE8\x4B\xCC\xCE\xFF",5);
}
static bool ccz_dialog_slots_owned() {
    return pointer(image,0x145B8D8)==image+0x7E18E0 && pointer(image,0x145B8C0)==image+0x7DC200 &&
           pointer(image,0x1478268)==image+0x896710 && pointer(image,0x14751C8)==image+0x87E3D0 && pointer(image,0x1478280)==image+0x87A690 &&
           pointer(image,0x13AF618)!=image+0x2FD830 && pointer(image,0x13AF608)!=image+0x2583C0 && pointer(image,0x13AF640)!=image+0x259B10;
}
// hireadv1218-5: 등용 조언 (personnel.recruit) is the report's child, on by default, and speaks from the dialog slots.
static bool advisor_dialogs_owned(bool on) {
    return (pointer(image,0x13AF618)!=image+0x2FD830)==on && (pointer(image,0x13AF608)!=image+0x2583C0)==on && (pointer(image,0x13AF640)!=image+0x259B10)==on;
}
static bool advisor_hud_owned() {
    return pointer(image,0x145B8D8)==image+0x7E18E0 && pointer(image,0x145B8C0)==image+0x7DC200 &&
           pointer(image,0x1478268)!=image+0x896710 && pointer(image,0x1478280)!=image+0x87A690;
}
// User/Claude 2026-10-29: tree slot/start mismatches isolate only placement edits.
static void terrain_trees_guard_tests() {
    check(terrain_trees_guards_match(),"tree slot and both native 16-byte starts match captured EXE");
    for(unsigned site:{terrain_trees::Slot,terrain_trees::UpdateRva,terrain_trees::SetterRva}) {
        unsigned length=site==terrain_trees::Slot?8:16;
        for(unsigned offset=0;offset<length;++offset) {
            image[site+offset]^=1;
            check(!terrain_trees_guards_match(),"every tree slot/start byte detects mismatch");
            image[site+offset]^=1;
        }
    }
    check(terrain_trees_guards_match() && code_ready(),"tree guard tests preserve native code and slot");
}
static HRESULT STDMETHODCALLTYPE terrain_foreign_texture(ID3D11Device *,const D3D11_TEXTURE2D_DESC *,const D3D11_SUBRESOURCE_DATA *,ID3D11Texture2D **) {return E_NOTIMPL;}
static void terrain_render_early_real_tests() {
    // User 2026-10-29 R1b: real windowless hardware probe in this fixture only.
    const LONG saved_enabled=enabled;auto saved_features=mod_features;
    enabled=1;mod_features.convenience=mod_features.terrain_edit=true;
    terrain_render::install_early();
    check(terrain_render::early_library && terrain_render::early_table && terrain_render_guards_match(),"real early system hardware device installs guarded slot before overlay");
    check(!terrain_render::slots[0].keep,"real early slot retains no temporary device");
    auto create=reinterpret_cast<decltype(&D3D11CreateDevice)>(GetProcAddress(terrain_render::early_library,"D3D11CreateDevice"));
    check(create!=nullptr,"early slot retains system implementation module");
    ID3D11Device *device=nullptr;
    check(SUCCEEDED(create(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,nullptr)) && device,"second real hardware device created without a window or swapchain");
    auto table=*reinterpret_cast<void ***>(device);terrain_render::on_device(device);
    check(table[5]==reinterpret_cast<void *>(&terrain_render::create_texture_2d) && terrain_render_guards_match(),"real game-like hardware table reuses or joins early hook");
    unsigned owned=0;for(const auto &s:terrain_render::slots)if(s.published)++owned;
    terrain_render::on_device(device);
    unsigned after=0;for(const auto &s:terrain_render::slots)if(s.published)++after;
    check(owned==after,"repeated real-device observation does not publish another slot");
    terrain_render::restore();
    for(const auto &s:terrain_render::slots)if(s.table)check(s.table[5]==reinterpret_cast<void *>(s.original) && !s.keep,"real early and late tables restore without probe device references");
    device->Release();enabled=saved_enabled;mod_features=saved_features;
}
static void terrain_render_owner_tests(HMODULE base,HMODULE combat) {
    // User/Claude 2026-10-29: a real Windows WARP device, in this fixture process
    // only. No game process, original game calls, game memory or texture writes.
    using Test=unsigned(__cdecl *)(unsigned,ID3D11Device *);
    auto test=reinterpret_cast<Test>(GetProcAddress(base,"SAN14TerrainRenderFixture"));
    check(test && !GetProcAddress(combat,"SAN14TerrainRenderFixture"),"terrain device slot has convenience owner only");
    check(test(0,nullptr)==5,"registered runtime slot is CreateTexture2D index five");
    HMODULE d3d=LoadLibraryW(L"d3d11.dll");check(d3d!=nullptr,"Windows D3D11 loaded for isolated owner test");
    auto create=reinterpret_cast<decltype(&D3D11CreateDevice)>(GetProcAddress(d3d,"D3D11CreateDevice"));
    check(create!=nullptr,"D3D11 device entry found");ID3D11Device *device=nullptr;
    check(SUCCEEDED(create(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,nullptr)) && device,"isolated WARP device created");
    auto table=*reinterpret_cast<void ***>(device);void *original=table[5];
    check(test(1,device)==1 && table[5]!=original,"registered owner accepts original D3D11 implementation and bytes");
    void *hook=table[5];check(test(1,device)==1 && table[5]==hook,"same runtime table is not installed twice");
    DWORD prior=0;check(VirtualProtect(table+5,sizeof(void *),PAGE_READWRITE,&prior)!=0,"fixture slot writable");
    InterlockedExchangePointer(table+5,reinterpret_cast<void *>(&terrain_foreign_texture));
    DWORD ignored=0;VirtualProtect(table+5,sizeof(void *),prior,&ignored);
    check(test(2,device)==7,"foreign slot disables renderer only, preserving terrain edit and convenience");
    check(test(3,device)==1 && table[5]==reinterpret_cast<void *>(&terrain_foreign_texture),"split rollback preserves foreign runtime owner");
    check(VirtualProtect(table+5,sizeof(void *),PAGE_READWRITE,&prior)!=0,"fixture slot restoration writable");
    InterlockedExchangePointer(table+5,hook);VirtualProtect(table+5,sizeof(void *),prior,&ignored);
    // Re-arm only the ownership bit in the fixture DLL, then exercise rollback
    // of our actual hook. This is distinct from overwriting a foreign owner.
    check(test(4,device)==1 && table[5]==original,"split rollback restores its registered runtime hook");
    device->Release();FreeLibrary(d3d);
}
#include "callsite_compat_fixture.inl"
int main(int argc,char **argv) {
    check(argc==2 || argc==3,"captured original text supplied");
    image=static_cast<Obj>(VirtualAlloc(nullptr,0x2A0B000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE));
    check(image!=nullptr,"synthetic image allocated");
    FILE *file=nullptr;check(fopen_s(&file,argv[1],"rb")==0,"captured text opened");
    check(fread(image+0x1000,1,kTextSize,file)==kTextSize,"complete original text read");fclose(file);
    auto dos=reinterpret_cast<IMAGE_DOS_HEADER *>(image);dos->e_magic=IMAGE_DOS_SIGNATURE;dos->e_lfanew=0x80;
    auto pe=reinterpret_cast<IMAGE_NT_HEADERS64 *>(image+0x80);pe->Signature=IMAGE_NT_SIGNATURE;pe->OptionalHeader.SizeOfImage=0x2A0B000;
    seed_pointers();check(code_ready(),"original captured text CRC matches");
    callsite_sortie_tests();
    speed_second_start_tests();
    check(diplomacy_intel_guards_match(),"diplomacy original code, calls and all screen slots match");
    // User 2026-11-02: never place the deferred UI gate over a foreign tail.
    for(unsigned offset=0;offset<5;++offset) {
        image[diplomacy_intel::final_tail+offset]^=1;
        check(!diplomacy_intel_guards_match(),"changed final-tail instruction disables diplomacy feature");
        image[diplomacy_intel::final_tail+offset]^=1;
    }
    check(advisor_briefing_guards_match(),"adviser briefing original functions and exact informational slots match");
    // User 2026-11-02: friendly/ally rejection must use a verified native ABI.
    check(ccz_combat::guards_match(),"CCZ combat call and native relation helpers match");
    for(unsigned rva:{0x22E690u,0x2CC630u})for(unsigned offset:{0u,0x2Fu}) {
        image[rva+offset]^=1;check(!ccz_combat::guards_match(),"foreign relation helper prevents CCZ combat publication");image[rva+offset]^=1;
    }
    {   // 2026-11-17 종군 중립군: our own published entry link on 22E690 keeps the guard; any foreign byte still fails it.
        CodeLink &l=ccz_band_links::links[0];
        check(prepare_link(l,0x22E690u,0xE9,image+0x1000),"band link prepared on the army-force entry");
        l.modified[5]=0x90;unsigned char saved[16];memcpy(saved,image+l.block,16);memcpy(image+l.block,l.modified,16);l.published=true;
        check(ccz_combat::guards_match(),"published band link keeps the CCZ combat guard");
        image[l.block+5]^=1;check(!ccz_combat::guards_match(),"foreign byte inside the band block fails the guard");image[l.block+5]^=1;
        image[0x22E690u+0x2F]^=1;check(!ccz_combat::guards_match(),"foreign byte past the band block fails the guard");image[0x22E690u+0x2F]^=1;
        l.published=false;check(!ccz_combat::guards_match(),"the same bytes without our published link fail the guard");
        memcpy(image+l.block,saved,16);l={};check(ccz_combat::guards_match(),"restored entry matches again");
    }
    {   // 2026-12-12 전법 발동률 균형 (user 「잘작동하네」 on local560; 「모드탭에서 바로적용으로」): the decision, and the CALL 16CC08 going in,
        // out (original bytes) and in again with the same bytes, as the mod window's combat row kCombatTacticRate does.
        Obj p=reinterpret_cast<Obj>(0x1000),c=reinterpret_cast<Obj>(0x2000);
        using tactic_rate_hook::pick;
        check(pick(true,1,p,p)==nullptr && pick(true,1,p,c)==p,"mode 1: the player reads the computer row, a computer stays there");
        check(pick(true,2,p,c)==c && pick(true,2,p,p)==p,"mode 2: a computer reads the player row, the player stays there");
        check(pick(false,1,p,p)==p && pick(false,2,p,c)==p && pick(true,0,p,c)==p && pick(true,3,p,c)==p,"off / no mode = original answer");
        check(pick(true,1,nullptr,c)==nullptr && pick(true,2,nullptr,c)==nullptr && pick(true,2,p,nullptr)==p,"no player (observer) = original");
        const unsigned site=0x16CC08u;
        check(tactic_rate_hook::site_matches(),"tactic roll CALL 330B90 + cmp r13,rax match the captured text");
        for(unsigned offset:{0u,1u,5u,7u}) {
            image[site+offset]^=1;check(!tactic_rate_hook::site_matches(),"a changed CALL or compare refuses the tactic-rate hook");image[site+offset]^=1;
        }
        const unsigned print_site=0x16CD65u;   // the debug-print CALL 369030 (tactic_roll lines, 2026-12-12 「어느경로로 터졌는지」)
        check(tactic_rate_hook::print_site_matches(),"tactic roll debug-print CALL 369030 matches the captured text");
        unsigned char original[8],first[8],print_original[5],print_first[5];memcpy(original,image+site,8);memcpy(print_original,image+print_site,5);
        const ModFeatures saved=mod_features;
        mod_features.ai_tactic_order=mod_features.ai_tactic_rate=true;mod_features.ai_tactic_rate_mode=2;
        check(tactic_rate_hook::prepare()==0 && tactic_rate_hook::publish(),"switched on: the tactic-rate hook goes in");
        int delta=0;memcpy(&delta,image+site+1,4);
        check(image[site]==0xE8 && image+site+5+delta!=image+0x330B90u && !memcmp(image+site+5,original+5,3),"the CALL now reaches the relay, the compare stays");
        memcpy(&delta,image+print_site+1,4);
        check(image[print_site]==0xE8 && image+print_site+5+delta!=image+0x369030u,"the debug-print CALL reaches the log relay");
        memcpy(first,image+site,8);memcpy(print_first,image+print_site,5);
        tactic_rate_hook::restore();
        check(!memcmp(image+site,original,8) && !memcmp(image+print_site,print_original,5) && tactic_rate_hook::site_matches() &&
              tactic_rate_hook::print_site_matches(),"switched off: the original bytes are back at both CALLs");
        check(tactic_rate_hook::prepare()==0 && tactic_rate_hook::publish() && !memcmp(image+site,first,8) && !memcmp(image+print_site,print_first,5),
              "switched on again: the same hook bytes at both CALLs");
        tactic_rate_hook::restore();
        check(!memcmp(image+site,original,8) && !memcmp(image+print_site,print_original,5),"off again: original");
        image[print_site+2]^=1;
        check(tactic_rate_hook::prepare()==0 && tactic_rate_hook::publish() && image[site]==0xE8 && !memcmp(image+site,first,8),
              "a foreign debug-print CALL leaves the rate hook on (only the log lines go)");
        tactic_rate_hook::restore();image[print_site+2]^=1;
        check(!memcmp(image+site,original,8) && !memcmp(image+print_site,print_original,5),"and restores cleanly");
        mod_features.ai_tactic_rate=false;
        check(tactic_rate_hook::prepare()==0 && tactic_rate_hook::publish() && !memcmp(image+site,original,8) && !memcmp(image+print_site,print_original,5),
              "switch off at start: nothing written");
        mod_features=saved;
    }
    // User 2026-11-02: headless report ABI and its caller must fail closed.
    for(const auto &g:advisor_briefing::guards)for(unsigned offset:{0u,g.size-1}) {
        image[g.rva+offset]^=1;
        bool yielded_scene=(offset==0 && (g.rva==0x6C6B10 || g.rva==0x6C6DD0));
        // compat1210c: a row listed in guard_prefixes passes when only its tail (past the head) differs (IP StatusColor/Condition).
        bool tail_tolerated=false;
        for(const auto &p:advisor_briefing::guard_prefixes)if(p.rva==g.rva && offset>=p.size)tail_tolerated=true;
        check(advisor_briefing_guards_match()==(yielded_scene || tail_tolerated),"only foreign scene-entry prologues and listed row tails yield; every other adviser guard remains strict");
        if(yielded_scene)check(advisor_briefing::scene_yield,"foreign scene prologue sets the scoped yield flag");
        image[g.rva+offset]^=1;
    }
    check(advisor_briefing_guards_match(),"scene guard mutation restores the original briefing guard state");
    for(const auto &p:advisor_briefing::guard_prefixes) {   // compat1210c: a foreign byte inside the head still fails
        image[p.rva+p.size-1]^=1;check(!advisor_briefing_guards_match(),"a byte inside a tolerated row head fails the adviser guard");image[p.rva+p.size-1]^=1;
    }
    for(const auto &g:diplomacy_intel::guards)for(unsigned offset:{0u,g.size-1}) {
        image[g.rva+offset]^=1;
        check(!diplomacy_intel_guards_match(),"foreign diplomacy code rejects its feature");
        image[g.rva+offset]^=1;
    }
    for(const auto &s:diplomacy_intel::slots) {
        image[s.rva]^=1;check(!diplomacy_intel_guards_match(),"foreign diplomacy slot rejected");image[s.rva]^=1;
    }
    check(diplomacy_intel_guards_match() && code_ready(),"diplomacy guard testing preserves original text");
    // User/Claude 2026-10-25: 183A30 per-segment path_fast and 184485 body patch.
    check(path_fast_guards_match(),"path fast entry, all helpers, buffer owners and debug address match");
    for(const auto &g:path_fast::guards)for(unsigned offset:{0u,g.size-1}) {
        image[g.rva+offset]^=1;
        check(!path_fast_guards_match(),"each changed path function independently rejects path fast");
        image[g.rva+offset]^=1;
    }
    // Simulate the already-published combat entry and distance kernel. Their five patched bytes (CodeLink keeps the other 11 bytes of the
    // atomic block; in 1a4a447d the distance guard of GA_2B255F starts at block offset 0xF) must not invalidate convenience guards.
    for(unsigned entry:{0x185710u,0x2B2550u,0x2ACB80u}) {
        unsigned char saved[16];memcpy(saved,image+entry,16);
        memset(image+entry,0xCC,5);
        check(path_fast_guards_match(),"existing combat/progress entry patches accepted");
        memcpy(image+entry,saved,16);
    }
    for(unsigned offset:{0u,1u}) {
        image[path_fast::clear_site+offset]^=1;
        check(!path_fast_guards_match(),"changed node clear site rejects only path_fast");
        check(area_index_guards_match(),"path clear mismatch preserves independent area guard");
        image[path_fast::clear_site+offset]^=1;
    }
    // 2026-12-17: the scenario editor's entry patch (base number extension, native_base_ext.inl) on 233FF0 and 234570 is read through; a
    // jump without its tag, or a change behind the seven bytes, still refuses.
    {
        Obj near_page=allocate_near(image+GA(GA_233FF0));check(near_page!=nullptr,"relay page near the image");
        memcpy(near_page,base_ext_site::kTag,base_ext_site::kTagBytes);
        for(unsigned rva:{GA(GA_233FF0),GA(GA_234570)}) {
            unsigned char saved[7];memcpy(saved,image+rva,7);
            for(unsigned i=0;i<7;++i)check(base_ext_site::original_byte(rva,GA(GA_2780F60),i)==saved[i],"original entry instruction rebuilt");
            const int to=static_cast<int>(near_page+base_ext_site::kTagBytes-(image+rva+5));
            image[rva]=0xE9;memcpy(image+rva+1,&to,4);image[rva+5]=image[rva+6]=0x90;
            check(path_fast_guards_match(),"base number entry patch keeps path_fast on");
            image[rva+7]^=1;check(!path_fast_guards_match(),"a change behind the entry patch refuses");image[rva+7]^=1;
            near_page[0]^=1;check(!path_fast_guards_match(),"a jump without the tag refuses");near_page[0]^=1;
            memcpy(image+rva,saved,7);
        }
        {   // 2026-12-18: 32E3B0 (number -> base), six bytes
            const unsigned rva=GA(GA_32E3B0);unsigned char saved[7];memcpy(saved,image+rva,7);
            check(!memcmp(saved,base_ext_site::kBaseBytes,base_ext_site::kBaseHead),"32E3B0 starts with the bytes that are put back");
            const int to=static_cast<int>(near_page+base_ext_site::kTagBytes-(image+rva+5));
            image[rva]=0xE9;memcpy(image+rva+1,&to,4);image[rva+5]=0x90;
            check(path_fast_guards_match(),"number to base patch keeps path_fast on");
            image[rva+6]^=1;check(!path_fast_guards_match(),"a change behind it refuses");image[rva+6]^=1;
            near_page[0]^=1;check(!path_fast_guards_match(),"its jump without the tag refuses");near_page[0]^=1;
            memcpy(image+rva,saved,7);
        }
        VirtualFree(near_page,0,MEM_RELEASE);
    }
    check(path_fast_guards_match() && code_ready(),"path guard checks preserve original code");
    // User decision 2026-10-25: area_index has an independent compatibility guard.
    check(area_index_guards_match(),"area index five fingerprints and three E8 callers match");
    for(const auto &g:area_index::guards)for(unsigned offset:{0u,g.size-1}) {
        image[g.rva+offset]^=1;
        check(!area_index_guards_match(),"each changed area function rejects its guard");
        image[g.rva+offset]^=1;
    }
    for(unsigned site:area_index::callers)for(unsigned offset:{0u,1u,4u}) {
        image[site+offset]^=1;
        check(!area_index_guards_match(),"each foreign area caller opcode or displacement rejected");
        image[site+offset]^=1;
    }
    check(area_index_guards_match() && code_ready(),"area guard checks leave original code intact");
    // User decision 2026-10-25: strategy_batch and its guard cases removed (screen corruption).
    terrain_trees_guard_tests();
    terrain_render_early_real_tests();
    HMODULE base=LoadLibraryW(L"SplitBaseFixture.dll"),combat=LoadLibraryW(L"SplitCombatFixture.dll");
    check(base && combat,"both real fixture DLLs loaded");
    chained_pointer_tests(base);
    terrain_render_owner_tests(base,combat);
    auto getter=reinterpret_cast<GetSplitCombatApi>(GetProcAddress(combat,"SAN14CombatGetApi"));
    check(getter && getter(99)==nullptr,"unknown cross-module ABI rejected");
    const SplitCombatApi *api=getter(split_module_abi);check(api && api->size==sizeof(SplitCombatApi),"combat API size and version");
    using Getter=const SplitFixtureApi *(__cdecl *)();
    auto base_get=reinterpret_cast<Getter>(GetProcAddress(base,"SAN14SplitFixtureGetApi"));
    auto combat_get=reinterpret_cast<Getter>(GetProcAddress(combat,"SAN14SplitFixtureGetApi"));
    check(base_get && combat_get,"test-only fixture exports present");
    auto pointer_rows=reinterpret_cast<unsigned (__cdecl *)()>(GetProcAddress(base,"SAN14SplitFixturePointerRows"));
    check(pointer_rows && pointer_rows()==1,"load-time split_pointers row naming terrain-unit values holds them (2026-11-16 multi-unit order)");
    const SplitFixtureApi *base_api=base_get();combat_fixture=combat_get();
    // User decision 2026-10-25: append compat coverage; retain every strict assertion below.
    if(argc==3 && strcmp(argv[2],"--failure")) {
        const char *mode=argv[2];
        unsigned all=(1u<<(sizeof(decode_probes)/sizeof(decode_probes[0])))-1;
        CodeReadiness ready={};
        check(code_unpacked_ready(ready) && text_exact,"strict decoding remains immediate");
        for(const auto &p:decode_probes)check(!memcmp(image+p.rva,p.bytes,5),"each decoding probe matches captured current-build text");
        ready={};
        check(!code_sample_ready(ready,1,all>>4) && !code_sample_ready(ready,1,all>>4),"encrypted majority never passes readiness");
        ready={};unsigned threshold=all>>3;
        check(!code_sample_ready(ready,1,threshold),"three-quarter match requires a second poll");
        check(!code_sample_ready(ready,2,threshold),"changing CRC resets stability");
        check(!code_sample_ready(ready,2,all^7u),"changing match mask resets stability even at the same count");
        check(code_sample_ready(ready,2,all^7u) && !text_exact,"stable three-quarter match accepts compat");
        ready={};
        for(unsigned i=0;i<code_poll_limit;++i)check(!code_sample_ready(ready,1,0),"encrypted polling stays blocked until timeout");
        check(!code_sample_ready(ready,1,all) && !code_sample_ready(ready,1,all),"timeout cannot accept later decoded text");
        unsigned char originals[12];
        for(unsigned i=0;i<12;++i) {originals[i]=image[decode_probes[i].rva];if(i<4)image[decode_probes[i].rva]^=0xFF;}
        ready={};check(!code_unpacked_ready(ready),"actual encrypted image rejected");Sleep(250);
        check(!code_unpacked_ready(ready),"stable encrypted image still rejected");
        image[decode_probes[3].rva]=originals[3];ready={};
        check(!code_unpacked_ready(ready),"actual 9-of-12 image waits");Sleep(250);
        check(code_unpacked_ready(ready) && !text_exact,"actual stable 9-of-12 image accepted");
        for(unsigned i=0;i<12;++i)image[decode_probes[i].rva]=originals[i];
        image[0x1000]^=1; // unrelated decoded code change; all hook signatures remain original
        using Install=bool(__cdecl *)(Obj,const SplitCombatApi *);
        using Features=unsigned(__cdecl *)();using Disable=void(__cdecl *)(unsigned);
        auto install_fixture=reinterpret_cast<Install>(GetProcAddress(base,"SAN14SplitFixtureInstall"));
        auto features=reinterpret_cast<Features>(GetProcAddress(base,"SAN14SplitFixtureFeatures"));
        auto disable=reinterpret_cast<Disable>(GetProcAddress(base,"SAN14SplitFixtureDisable"));
        check(install_fixture && features && disable,"compat fixture controls found");
        // W5 standalone-DLL scenarios: each root DLL (built without the other's modules since the W5 include lists) prepares, publishes and
        // rolls back ALONE, with nothing of the other DLL present (the loader passes no combat API when the combat DLL is absent).
        if(!strcmp(mode,"--combat-alone")) {
            check(combat_fixture->prepare(image,nullptr) && combat_fixture->publish(),"combat DLL prepares and publishes with no convenience DLL");
            check(image[0x175950]==0xE9 && image[0x27AAC0]==0xE9 && pointer(image,0x1347518)!=image+0x201C0,"combat DLL owns damage, build permission and the AI nodes alone");
            check(image[0x2B2A90]!=0xE9 && image[0x297070]!=0xE9 && image[0x304D70]!=0xE9 && image[0x658DF0]==0x40 && pointer(image,0x1349E98)==image+0x36E80,
                  "no convenience hook exists when the convenience DLL is absent");
            check(shared_slots_native(),"combat alone leaves every shared UI slot native");
            combat_fixture->rollback();
            check(image[0x175950]!=0xE9 && pointer(image,0x1347518)==image+0x201C0,"combat alone rolls back its own hooks");
            printf("{\"status\":\"split_compat_fixture_passed\",\"case\":\"%s\",\"checks\":%u,\"gameplay_verified\":false}\n",mode,checks);
            return 0;
        }
        if(!strcmp(mode,"--base-alone")) {
            check(base_api->prepare(image,nullptr) && base_api->publish(),"convenience DLL prepares and publishes with no combat DLL");
            check(image[0x2B2A90]==0xE9 && image[0x304D70]==0xE9 && image[0x297070]==0xE9 && pointer(image,0x1349E98)!=image+0x36E80,"convenience DLL owns adjacency, population and the domestic tick alone");
            check(image[0x175950]!=0xE9 && image[0x27AAC0]!=0xE9 && pointer(image,0x1347518)==image+0x201C0 && pointer(image,0x1346C98)==image+0x1F380,
                  "no combat hook exists when the combat DLL is absent");
            base_api->rollback();
            check(image[0x2B2A90]!=0xE9 && image[0x304D70]!=0xE9 && pointer(image,0x1349E98)==image+0x36E80,"convenience alone rolls back its own hooks");
            printf("{\"status\":\"split_compat_fixture_passed\",\"case\":\"%s\",\"checks\":%u,\"gameplay_verified\":false}\n",mode,checks);
            return 0;
        }
        bool ccz=!strcmp(mode,"--ccz"),ccz_guard=!strcmp(mode,"--ccz-guard"),merit=!strcmp(mode,"--merit"),save=!strcmp(mode,"--save");
        bool off=!strcmp(mode,"--off"),empty=!strcmp(mode,"--empty"),combat_guard=!strcmp(mode,"--combat-guard");
        bool base_failure=!strcmp(mode,"--base-failure"),combat_failure=!strcmp(mode,"--combat-failure");
        bool base_prepare=!strcmp(mode,"--base-prepare"),both=!strcmp(mode,"--both-failure");
        bool recheck=!strcmp(mode,"--recheck");
        // 2026-11-05 local3 (user: a refused optional feature switches only itself off): "--opt-<feature>" makes that ONE optional
        // publication step fail after it really wrote its hooks (fail_after(2000+step), src/native_split_install.inl). The module
        // must still publish, the failed feature must be taken back and off, every other feature must stay published and on.
        // indep1222-3: --base-failure is one more of these (core link 2, the city tick); --core-<step> covers every shared place.
        struct Optional {const char *mode;unsigned step,bit;};
        static const Optional optionals[]={{"--opt-merit",3,2},{"--opt-recruit",4,64},{"--opt-recruit-ai",6,1024},{"--opt-injury",7,128},
            {"--opt-awards",8,512},{"--opt-loyalty",9,256},{"--opt-expert",10,16},
            // s53c (2026-12-15, refactor1214-11): merit's own links refused after they were written (step 17). Only merit goes
            // off; the save host stays, so awards (warehouse sidecar) and the other sidecars keep working.
            {"--opt-merit-gameplay",17,2}};
        int optional=-1;
        for(unsigned i=0;i<sizeof(optionals)/sizeof(optionals[0]);++i)if(!strcmp(mode,optionals[i].mode))optional=static_cast<int>(i);
        unsigned char loyalty_before[4];memcpy(loyalty_before,image+0x34CB96,sizeof(loyalty_before));
        bool briefing=!strcmp(mode,"--briefing"),briefing_guard=!strcmp(mode,"--briefing-guard"),briefing_pointer_guard=!strcmp(mode,"--briefing-pointer-guard");
        if(optional>=0)disable(8);   // 등용 조언 is the report's child: --opt-recruit needs the report on
        if(briefing || briefing_guard)disable(1|8); // 2026-10-26: HUD can serve briefing with unified personnel OFF.
        if(ccz || ccz_guard || recheck)disable(16);
        if(briefing_guard)image[0x9332B0]^=1;
        if(ccz_guard)*reinterpret_cast<Obj *>(image+0x13AF618)=image+0x1234;
        if(briefing_pointer_guard){disable(8);*reinterpret_cast<Obj *>(image+0x1478268)=image+0x1234;}
        if(merit || off)image[0x234880]^=1;
        if(save)image[0x3FA342]^=1;
        if(off)disable(3);
        if(empty)disable(4);
        if(combat_guard || both)image[0xD3516]^=1;
        if(base_failure)base_api->fail_after(3);
        // indep1222-3 (user 2026-12-22 「각각 스위치가 독립적으로 작동하게」): one shared place refused, at its preparation (p) or after its
        // hook was really written; only the switches riding it go off, their bytes are the original ones, every neighbour is in.
        struct Core {const char *mode;unsigned fail,off;};   // off: feature bits that must go
        static const Core cores[]={{"--core-0",1,16},{"--core-1",2,16},{"--core-2",3,4|128|512|kFreeBit},{"--core-3",4,kFreeBit},{"--core-4",5,kFreeBit},
            {"--core-5",6,8},{"--core-p0",5000,16},{"--core-p1",5001,16},{"--core-p2",5002,4|128|512|kFreeBit},{"--core-p3",5003,kFreeBit},
            {"--core-p4",5004,kFreeBit},{"--core-p5",5005,8},{"--slot-domestic-1",0x40000000u|0x1349E98,4|kFreeBit},
            {"--slot-domestic-2",0x40000000u|0x134F918,4|kFreeBit},{"--slot-hud-1",0x40000000u|0x1478268,32|64},
            {"--slot-hud-2",0x40000000u|0x1478280,32|64},{"--slot-dialog-1",0x40000000u|0x13AF618,1u<<12|64},
            {"--slot-dialog-3",0x40000000u|0x13AF608,1u<<12|64}};
        for(const Core &c:cores)if(!strcmp(mode,c.mode)) {
            disable(8|16);   // the report, 등용 조언 and the sprites on: every shared slot is in use
            unsigned char before[3][8];const unsigned text[3]={0x1EE815,0x36F83,0x16AEF4};
            for(unsigned i=0;i<3;++i)memcpy(before[i],image+text[i],8);
            base_api->fail_after(c.fail);
            check(install_fixture(image,api),"a refused shared place leaves the module in");
            const unsigned on=features(),all_on=4|8|16|32|64|128|256|512|1024|(1u<<12)|kFreeBit;
            check((on&all_on)==(all_on&~c.off),"exactly the switches riding the refused place are off");
            const bool rules=!(c.off&16),tick=!(c.off&128),domestic=!(c.off&4),free=!(c.off&kFreeBit),hud=!(c.off&32),dialogs=c.fail!=(0x40000000u|0x13AF618) && c.fail!=(0x40000000u|0x13AF608);
            check((memcmp(before[2],image+text[2],8)!=0)==rules && (image[0x2B2A90]==0xE9)==rules && (image[0x658DF0]==0xE9)==rules,"pair scope, adjacency and the expert hooks go or stay together");
            check((image[0x297070]==0xE9)==tick,"the city tick");
            check((memcmp(before[0],image+text[0],8)!=0)==free && (memcmp(before[1],image+text[1],8)!=0)==free,"the cost and budget links go or stay together");
            check((image[0x304D70]==0xE9)==!(c.off&8),"population");
            check((pointer(image,0x1349E98)!=image+0x36E80)==domestic && (pointer(image,0x134F918)!=image+0x7B0B0)==domestic,"the two domestic slots go or stay together");
            check((pointer(image,0x1478268)!=image+0x896710)==hud && (pointer(image,0x1478280)!=image+0x87A690)==hud,"the two HUD slots go or stay together");
            check((pointer(image,0x13AF618)!=image+0x2FD830)==dialogs && (pointer(image,0x13AF640)!=image+0x259B10)==dialogs && (pointer(image,0x13AF608)!=image+0x2583C0)==dialogs,"the three dialog slots go or stay together");
            check(image[0x175950]==0xE9 && pointer(image,0x1347518)!=image+0x201C0,"the combat module is untouched");
            check(image[0x3FA342]==0xE8 && pointer(image,0x134FE18)!=image+0x7C300,"the save host and 컴퓨터 등용 stay");
            base_api->rollback();combat_fixture->rollback();
            for(unsigned i=0;i<3;++i)check(!memcmp(before[i],image+text[i],8),"rollback leaves the original bytes");
            check(image[0x297070]!=0xE9 && image[0x304D70]!=0xE9 && pointer(image,0x1349E98)==image+0x36E80 && pointer(image,0x1478268)==image+0x896710 && pointer(image,0x13AF618)==image+0x2FD830,"and the original slots");
            printf("{\"status\":\"split_core_fixture_passed\",\"case\":\"%s\",\"checks\":%u}\n",mode,checks);
            return 0;
        }
        // indep1222-3: one place of the combat module refused after it was really written, or foreign from the start (-g): only the switch
        // that rides it goes off; the command's own places and the whole convenience module stay.
        auto combat_features=reinterpret_cast<Features>(GetProcAddress(combat,"SAN14SplitFixtureFeatures"));
        struct Node {const char *mode;unsigned slot,original,off;};
        static const Node nodes[]={{"--node-person",0x13542C0,0x8F810,1u<<13},{"--node-foothold",0x1350268,0x7EBA0,7u<<14},{"--node-minus",0x13547C8,0x92080,1u<<14},
            {"--node-threshold",0x1354D80,0x922F0,1u<<16},{"--node-hire",0x134B390,0x2DAB0,1u<<17},{"--node-trade",0x134CC78,0x54CE0,1u<<18},
            {"--node-build-1",0x1349260,0x2AB90,1u<<19},{"--node-build-2",0x1349F48,0x37210,1u<<19},{"--node-build-3",0x134A000,0x3A200,1u<<19},{"--node-damage",0,0,1u<<20}};
        for(const Node &c:nodes)for(int foreign=0;foreign<2;++foreign) {
            char name[40];sprintf_s(name,"%s%s",c.mode,foreign?"-g":"");
            if(strcmp(mode,name))continue;
            *reinterpret_cast<Obj *>(image+0x1354D80)=image+0x922F0;
            reinterpret_cast<Disable>(GetProcAddress(combat,"SAN14SplitFixtureDisable"))(128);   // every switch that has a place of its own on
            unsigned char damage[5];memcpy(damage,image+0x175950,5);
            if(foreign) {if(c.slot)*reinterpret_cast<Obj *>(image+c.slot)=image+0x1234;else image[0x175950]^=1;}
            else combat_fixture->fail_after(c.slot?0x40000000u|c.slot:2u);
            check(install_fixture(image,api),"a refused combat place leaves both modules in");
            const unsigned on=combat_features(),all_on=0xFFu<<13;
            check((on&all_on)==(all_on&~c.off),"exactly the switches riding the refused place are off");
            for(const Node &n:nodes)if(n.slot) {
                const bool hooked=pointer(image,n.slot)!=image+n.original && pointer(image,n.slot)!=image+0x1234;
                // 92080 serves only the recheck fix, which rides 7EBA0 too
                const bool out=n.slot==c.slot || (n.off&c.off && n.off==(1u<<19)) || (c.slot==0x1350268 && (n.slot==0x13547C8 || n.slot==0x1354D80));
                check(hooked==!out,"every other node slot is in, the refused switch's own are original");
            }
            check(pointer(image,0x1347518)!=image+0x201C0 && pointer(image,0x1346C98)!=image+0x1F380 && pointer(image,0x134E518)!=image+0x69AB0 && pointer(image,0x134DF20)!=image+0x61C90,"the command's four nodes are in");
            check(image[0x27AAC0]==0xE9 && image[0x1EDC30]==0xE9 && (image[0x175950]==0xE9)==(c.slot!=0),"the build permission and the departure entry are in; the damage entry follows its switch");
            check(image[0x2B2A90]==0xE9 && image[0x304D70]==0xE9,"the convenience module is untouched");
            if(c.off&(0xFu<<13)) {   // the switches a live key can put on again
                reinterpret_cast<void(__cdecl *)()>(GetProcAddress(combat,"SAN14SplitFixtureLiveOn"))();
                if(c.slot==0x1354D80 && !foreign)   // a row of its own (kCombatEval): the late install tries again; switch and slot agree
                    check(((combat_features()&c.off)!=0)==(pointer(image,c.slot)!=image+c.original),"the threshold switch is on exactly while its slot is ours");
                else {
                check(!(combat_features()&c.off),"the mod window cannot put a refused place's switches on");
                check(pointer(image,c.slot)==image+(foreign?0x1234u:c.original),"nor write its slot");
                }
            }
            base_api->rollback();combat_fixture->rollback();
            for(const Node &n:nodes)if(n.slot)check(pointer(image,n.slot)==image+(foreign && n.slot==c.slot?0x1234u:n.original),"rollback leaves the original slots (or the other mod's)");
            if(!foreign || c.slot)check(!memcmp(damage,image+0x175950,5),"and the damage entry");
            printf("{\"status\":\"split_core_fixture_passed\",\"case\":\"%s\",\"checks\":%u}\n",mode,checks);
            return 0;
        }
        // indep1222-3: who holds the combat module's places that other tabs use (native_combat_standin.inl).
        if(!strncmp(mode,"--owner-",8)) {
            const char *which=mode+8;
            const bool none=!strcmp(which,"none"),refused=!strcmp(which,"refused"),in=!strcmp(which,"in"),late_in=!strcmp(which,"late-in"),late_refused=!strcmp(which,"late-refused");
            check(none || refused || in || late_in || late_refused,"known owner case");
            const bool late=late_in || late_refused;
            static const SplitCombatApi absent={sizeof(SplitCombatApi),split_module_abi,+[](unsigned char *)->bool{return false;},+[]()->bool{return false;},+[](){},+[](){},+[](int){}};
            auto combat_disable=reinterpret_cast<Disable>(GetProcAddress(combat,"SAN14SplitFixtureDisable"));
            auto late_run=reinterpret_cast<void(__cdecl *)()>(GetProcAddress(base,"SAN14SplitFixtureLate"));
            *reinterpret_cast<Obj *>(image+0x1354D80)=image+0x922F0;
            disable(64|(late?32u:0u));combat_disable(64);
            const unsigned sites[]={0xB8EF,0xB95A,0x184FF9,0x1CBA11,0x26AB48,0xC39F4,0xAFFA3,0xAFFB0};
            unsigned char before[8][5];for(unsigned i=0;i<8;++i) {memcpy(before[i],image+sites[i],5);check(before[i][0]==0xE8,"captured CALL");}
            // The module a CALL now leads to: relay jump FF 25 / 48 B8 .. = its thunk's address.
            auto owner_of=[&](unsigned site)->HMODULE {
                int d;memcpy(&d,image+site+1,4);Obj to=image+site+5+d;
                for(unsigned i=0;i<16;++i) {uintptr_t v;memcpy(&v,to+i,8);HMODULE m=nullptr;
                    if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(v),&m) && (m==base || m==combat))return m;}
                return nullptr;
            };
            auto held=[&](HMODULE want) {
                for(unsigned i=0;i<8;++i) {
                    const bool changed=memcmp(before[i],image+sites[i],5)!=0;
                    check(changed==(want!=nullptr),want?"the owner's CALL is in":"nobody takes the CALL");
                    if(want)check(owner_of(sites[i])==want,"the CALL leads to its one owner");
                }
                check((image[0x1EDC30]==0xE9)==(want!=nullptr),"the departure entry has the same owner");
            };
            if(refused)combat_fixture->fail_after(1);
            check(install_fixture(image,none?&absent:api),"the convenience module is in");
            check(image[0x2B2A90]==0xE9,"with its own hooks");
            if(late) {
                held(nullptr);
                if(late_refused)combat_fixture->fail_after(1);
                late_run();
            }
            held(in || late_in?combat:base);
            check((image[0x175950]==0xE9)==(in || late_in),"no combat rule without the combat module");
            static AmbushTable written={sizeof(AmbushTable),kAmbushVersion,0,{},{}};bool read=false;
            const bool march=reinterpret_cast<bool(__cdecl *)(AmbushTable *,bool *)>(GetProcAddress(base,"SAN14SplitFixtureAmbush"))(&written,&read);
            check(march==!(in || late_in) && read,"the stand-in applies the hidden march, reading the table the ambush module writes, only when it holds the places");
            base_api->rollback();combat_fixture->rollback();
            for(unsigned i=0;i<8;++i)check(!memcmp(before[i],image+sites[i],5),"rollback leaves the original CALLs");
            check(image[0x1EDC30]!=0xE9,"and the departure entry");
            printf("{\"status\":\"split_owner_fixture_passed\",\"case\":\"%s\",\"checks\":%u}\n",mode,checks);
            return 0;
        }
        if(optional>=0)base_api->fail_after(2000+optionals[optional].step);
        if(combat_failure)combat_fixture->fail_after(1);
        if(base_prepare || both)base_api->fail_after(1000);
        if(recheck) {
            // First prepare with native pointers, then change one owner before publication.
            *reinterpret_cast<Obj *>(image+0x13AF618)=image+0x2FD830;
            check(combat_fixture->prepare(image,nullptr) && base_api->prepare(image,api),"compat modules prepared for second guard pass");
            *reinterpret_cast<Obj *>(image+0x13AF618)=image+0x1234;
            check(combat_fixture->publish() && base_api->publish(),"publish-time mismatch only disables its feature");
        } else check(install_fixture(image,api)!=both,"independent coordinator returns success iff at least one owner succeeds");
        bool combat_owned=image[0x175950]==0xE9;
        // expert failure takes battle_rules (pair scope + adjacency, core link 1) back as one feature: its own marker is the domestic tick
        bool base_owned=image[optional==6?0x297070:0x2B2A90]==0xE9;
        if(briefing || briefing_guard || briefing_pointer_guard) {
            check((features()&1)==0,"user decision 2026-11-03: removed unified diagnostic bit remains zero");
            if(!briefing_pointer_guard)check((pointer(image,0x1478268)!=image+0x896710)==briefing,"advisor HUD enabled only for a compatible briefing");
            if(briefing)check(advisor_hud_owned(),"advisor briefing owns HUD slots without enabling CCZ dialogs or tactic selection");
            else if(briefing_pointer_guard)check(pointer(image,0x1478268)==image+0x1234 && (features()&32)==0,"user decision 2026-11-03: advisor HUD pointer mismatch preserves foreign owner and disables advisor only");
            else if(briefing_guard)check(pointer(image,0x1478268)==image+0x896710 && (features()&32)==0,"advisor byte guard disables only briefing and leaves HUD slots native");
            check(pointer(image,0x145B8D8)==image+0x7E18E0 && advisor_dialogs_owned((features()&64)!=0),"briefing leaves the removed tactic slot native; the dialog slots follow 등용 조언 alone");
            if(!briefing)check((features()&64)==0,"without the report no 등용 조언");
            check(base_owned && combat_owned,"briefing guard failure preserves independent convenience and combat features");
        }
        if(ccz || ccz_guard) {
            check((features()&1)==0,"user decision 2026-11-03: removed unified diagnostic bit remains zero");
            if(ccz)check(ccz_dialog_slots_owned(),"all CCZ shared dialog slots are owned only when ccz_sprites is enabled");
            if(ccz_guard)check(pointer(image,0x13AF618)==image+0x1234 && (features()&1)==0,"CCZ foreign pointer is preserved and ccz_sprites alone is disabled");
            check(pointer(image,0x1478268)==image+0x896710 && pointer(image,0x1478280)==image+0x87A690,"CCZ dialog owner does not claim advisor HUD");
            if(ccz_guard)check(base_owned && combat_owned,"CCZ pointer mismatch preserves independent convenience and combat features");
        }
        if(optional>=0) {
            // published(0..6): merit, recruit, recruit_ai, injury, awards, loyalty, expert hooks of the synthetic image
            auto published=[&](unsigned which)->bool {
                switch(which) {
                case 0:return image[0x234880]==0xE9;
                case 1:return pointer(image,0x1444070)!=image+0x6F3FF0;
                case 2:return pointer(image,0x134FE18)!=image+0x7C300;
                case 3:return pointer(image,0x1349B20)!=image+0x35A70;
                case 4:return pointer(image,0x134C1D0)!=image+0x54250;
                case 5:return memcmp(image+0x34CB96,loyalty_before,sizeof(loyalty_before))!=0;
                default:return image[0x658DF0]==0xE9;
                }
            };
            const unsigned flags=features();
            const int failed=optional==7?0:optional;   // --opt-merit-gameplay fails the merit row
            check(base_owned && combat_owned && image[0x304D70]==0xE9,"optional feature failure keeps the shared core links and the combat module published");
            for(unsigned which=0;which<7;++which) {
                // merit failure also takes the awards warehouse sidecar dependency off (awards need the merit save hosts);
                // a merit gameplay failure (s53c) keeps the save hosts and awards
                const bool expect_off=which==static_cast<unsigned>(failed) || (optional==0 && which==4);
                check(published(which)==!expect_off,expect_off?"failed optional feature is taken back":"other optional features stay published");
                check(((flags&optionals[which].bit)!=0)==!expect_off,expect_off?"failed optional feature is switched off":"other optional features stay on");
            }
            if(optional==0)check(pointer(image,0x13E9A30)==image+0x50DD30,"failed merit takes its save sidecar host back");
            if(optional==7)check(image[0x3FA342]==0xE8 && pointer(image,0x13E9A30)!=image+0x50DD30 && pointer(image,0x13E9188)!=image+0x50BD20,
                                 "s53c: failed merit gameplay keeps the save link and the save/load sidecar hosts");
            if(optional==6)check(image[0x2B2A90]!=0xE9 && pointer(image,0x142C748)==image+0x660E20,"failed expert takes its core link and UI slots back");
        }
        check(combat_owned==!(combat_guard || combat_failure || both),"combat failure affects combat ownership only");
        check(base_owned==!(empty || base_prepare || both),"convenience failure or empty set leaves combat intact");
        if(base_failure)check(image[0x297070]!=0xE9 && image[0x304D70]==0xE9 && image[0x658DF0]==0xE9,"indep1222-3: a refused city tick takes its subscribers out, the rest of the module stays");
        if(ccz_guard || off || recheck) {
            check((features()&1)==0 && pointer(image,0x145B8D8)==image+0x7E18E0 && pointer(image,0x1478268)==image+0x896710,"removed tactic slots remain native and foreign CCZ/HUD owners are preserved");
        }
        if(merit || off || save)check(!(features()&2) && image[0x234880]!=0xE9,"merit mismatch/disabled switch skips merit hooks");
        if(ccz || ccz_guard || merit || off || recheck)check((features()&28)==28 && base_owned && combat_owned,"unrelated convenience and combat features survive");
        if(merit || off)check(image[0x3FA342]==0xE8 && pointer(image,0x13E9A30)!=image+0x50DD30,"guarded save sidecar remains independent of disabled merit gameplay");
        if(save)check(image[0x3FA342]!=0xE8 && pointer(image,0x13E9A30)==image+0x50DD30 && base_owned && combat_owned,"bad save guard skips sidecar and preserves both owners");
        if(combat_failure || combat_guard)check(pointer(image,0x1347518)==image+0x201C0 && base_owned,"failed combat restores its own partial writes");
        if(base_failure || base_prepare)check(pointer(image,0x1349E98)==image+0x36E80 && combat_owned,"failed convenience restores its own partial writes");
        base_api->rollback();combat_fixture->rollback();
        check(image[0x175950]!=0xE9 && image[0x2B2A90]!=0xE9,"each owner rolls back its own hooks");
        printf("{\"status\":\"split_compat_fixture_passed\",\"case\":\"%s\",\"checks\":%u,\"gameplay_verified\":false}\n",mode,checks);
        return 0;
    }
    check(combat_fixture->prepare(image,nullptr) && base_api->prepare(image,api),"both modules prepare against unchanged original code");
    check(code_ready(),"preparation does not mutate game code");
    check(combat_fixture->publish(),"combat hooks published");
    check(shared_slots_native(),"combat leaves advisor HUD, CCZ dialogs and removed tactic slots native");
    check(pointer(image,0x1347518)!=image+0x201C0 && pointer(image,0x1349E98)==image+0x36E80,"combat leaves domestic slots native");
    check(image[0x175950]==0xE9 && image[0x27AAC0]==0xE9 && image[0x2B2A90]!=0xE9 && image[0x304D70]!=0xE9,"combat owns damage observation and building, excludes adjacency and population");
    check(image[0x658DF0]==0x40 && image[0x2AAF30]==0x48 && image[0x174AF4]==0xE8 &&
          pointer(image,0x142C748)==image+0x660E20 && pointer(image,0x141ED88)==image+0x5A9A60 &&
          pointer(image,0x141EDB0)==image+0x649CD0 && pointer(image,0x142C7B8)==image+0x661470,
          "combat module leaves expert settings UI and input callbacks untouched");
    if(argc==3) {
        base_api->fail_after(3);
        check(base_api->publish() && image[0x297070]!=0xE9 && image[0x2B2A90]==0xE9 && image[0x304D70]==0xE9,"indep1222-3: a refused city tick is taken back alone");
        base_api->rollback();   // the coordinator's whole rollback still restores everything
        check(shared_slots_native(),"failed convenience publication restores advisor HUD, CCZ dialogs and removed tactic slots");
        check(image[0x2B2A90]!=0xE9 && image[0x297070]!=0xE9 && pointer(image,0x1349E98)==image+0x36E80,"partially published base hooks rolled back");
        combat_fixture->rollback();check(code_ready(),"coordinated failure restores original complete code CRC");
        printf("{\"status\":\"split_module_failure_fixture_passed\",\"checks\":%u}\n",checks);return 0;
    }
    check(base_api->publish(),"other module publishes after combat without guard conflicts");
    check(shared_slots_native(),"default feature set leaves optional HUD and CCZ dialog slots native");
    check(pointer(image,0x1349E98)!=image+0x36E80 && image[0x2B2A90]==0xE9 && image[0x304D70]==0xE9,"other module owns domestic adjacency and population");
    check(image[0x1EDC30]==0xE9 && image[0x297070]==0xE9 && pointer(image,0x1349B20)!=image+0x35A70,"sortie plus independent injury protection coexist");
    check(image[0x658DF0]==0xE9 && image[0x658DF5]==0x90 && pointer(image,0x142C748)!=image+0x660E20 &&
          pointer(image,0x141ED58)!=image+0x5BBA10 && pointer(image,0x141ED88)!=image+0x5A9A60 &&
          pointer(image,0x141EDB0)!=image+0x649CD0 && pointer(image,0x142C7B8)!=image+0x661470,
          "convenience alone publishes expert UI and 2026-10-23 preset selection/lifetime hooks");
    unsigned char expert_tail[32];memcpy(expert_tail,image+0x658DF6,sizeof(expert_tail));
    const unsigned char restore_pushes[]={0x41,0x5F,0x41,0x5E,0x5F};
    memcpy(image+0x658DF6,restore_pushes,sizeof(restore_pushes));
    absolute_jump(image+0x658DFB,reinterpret_cast<void *>(&mock_expert_population));
    reinterpret_cast<ExpertPopulate>(image+0x658DF0)(nullptr,image+32,image+48,image+64);
    check(expert_population_calls==1,"actual expert entry jump and relocated three-push gate return safely");
    memcpy(image+0x658DF6,expert_tail,sizeof(expert_tail));
    check(image[0x2AAF30]==0xE9 && image[0x2AAF35]==0x90 && image[0x2AAF36]==0x90,
          "convenience publishes the seven-byte native unit power entry guard");
    unsigned char power_tail[16];memcpy(power_tail,image+0x2AAF37,sizeof(power_tail));
    absolute_jump(image+0x2AAF37,reinterpret_cast<void *>(&mock_expert_power));
    check(reinterpret_cast<ExpertUnitPower>(image+0x2AAF30)(image+32,image+48,7,9)==123.75f && expert_power_calls==1,
          "actual native unit power entry and relocated home-space instructions return safely");
    memcpy(image+0x2AAF37,power_tail,sizeof(power_tail));
    // With policies still disabled, execute only our synthetic original tail.
    unsigned char original[16];memcpy(original,image+0x35A70,16);
    absolute_jump(image+0x35A70,reinterpret_cast<void *>(&mock_departure));
    check(base_api->departure()==77 && combat_fixture->scope()==0,"cross-DLL scope restored after original departure returns");
    memcpy(image+0x35A70,original,16);
    check(!base_api->publish() && !combat_fixture->publish(),"duplicate publication rejected");
    combat_fixture->rollback();
    check(shared_slots_native(),"combat rollback preserves convenience independence and removed feature slots");
    check(pointer(image,0x1347518)==image+0x201C0 && pointer(image,0x13542C0)==image+0x8F810 && pointer(image,0x1350268)==image+0x7EBA0 && pointer(image,0x13547C8)==image+0x92080 && image[0x1EDC30]!=0xE9,"combat rollback restores its owned sites");
    check(pointer(image,0x1349E98)!=image+0x36E80 && image[0x2B2A90]==0xE9,"combat rollback preserves other module");
    base_api->rollback();check(code_ready(),"combined rollback restores exact original text CRC");
    check(shared_slots_native(),"convenience rollback restores advisor HUD, CCZ dialogs and removed tactic slots");
    check(pointer(image,0x1349B20)==image+0x35A70 && pointer(image,0x1349E98)==image+0x36E80,"other rollback restores injury and domestic slots");
    check(pointer(image,0x141EF18)==image+0x5A9950 && pointer(image,0x141ED58)==image+0x5BBA10 &&
          pointer(image,0x142C748)==image+0x660E20 && pointer(image,0x142C780)==image+0x661ED0 &&
          pointer(image,0x142C828)==image+0x660F00 && pointer(image,0x141ED88)==image+0x5A9A60 &&
          pointer(image,0x141EDB0)==image+0x649CD0 && pointer(image,0x142C7B8)==image+0x661470,
          "rollback restores every expert UI vtable including 2026-10-23 preset selection/lifetime slots");
    printf("{\"status\":\"split_module_fixture_passed\",\"checks\":%u,\"gameplay_verified\":false}\n",checks);
    // Modules remain loaded until process exit; no gate is unloaded in flight.
    return 0;
}
