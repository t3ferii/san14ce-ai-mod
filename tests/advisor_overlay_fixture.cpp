#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi1_2.h>
#include <wincodec.h>
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"windowscodecs.lib")
#include <algorithm>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <thread>
#define COST_SCOPE(name) do {} while(0)
namespace unified_overlay {static int buffer_width=1920,buffer_height=1080;static unsigned starts;static void install(){++starts;}static HWND bound_window(){return nullptr;}}
#ifndef NO_RUNTIME_LOG
static unsigned portrait_sample_logs,portrait_accept_logs;
static void log_event(const char *kind,unsigned,unsigned,unsigned accepted){if(strcmp(kind,"advisor_portrait_sample")==0){++portrait_sample_logs;portrait_accept_logs+=accepted;}}
#endif
namespace layout_client {static int input_block(const char *,int){return 0;} static bool input_blocked(){return false;}}   // local471 keyboard block (Layout)
static const wchar_t *skin_pack=L"../../assets/advisor/skins.bin";   // run from build/development
static bool mod_ini_path(wchar_t *out,const wchar_t *file){return wcscmp(file,L"assets\\advisor\\skins.bin")==0 && wcscpy_s(out,MAX_PATH,skin_pack)==0;}
#include "../src/native_advisor_overlay.inl"
#include "../src/native_advisor_companion.inl"
#include <memory>
#include "../src/native_advisor_overlay_bridge.inl"
static unsigned checks;
static void check(bool value,const char *why){++checks;if(!value){fprintf(stderr,"%s\n",why);exit(1);}}
static void bitmap(const char *path,const std::vector<unsigned> &p,int w,int h) {
    BITMAPFILEHEADER file{};file.bfType=0x4D42;file.bfOffBits=sizeof(file)+sizeof(BITMAPINFOHEADER);file.bfSize=file.bfOffBits+w*h*4;
    BITMAPINFOHEADER info{};info.biSize=sizeof(info);info.biWidth=w;info.biHeight=-h;info.biPlanes=1;info.biBitCount=32;
    FILE *f=nullptr;check(fopen_s(&f,path,"wb")==0,"renderer preview file opened");fwrite(&file,1,sizeof(file),f);fwrite(&info,1,sizeof(info),f);fwrite(p.data(),4,p.size(),f);fclose(f);
}
static void png(const wchar_t *path,const std::vector<unsigned> &pixels,UINT w,UINT h){
    IWICImagingFactory *factory=nullptr;IWICStream *stream=nullptr;IWICBitmapEncoder *encoder=nullptr;IWICBitmapFrameEncode *frame=nullptr;IPropertyBag2 *properties=nullptr;
    check(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))),"PNG encoder factory");
    check(SUCCEEDED(factory->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(path,GENERIC_WRITE)),"PNG preview output");
    check(SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder)) && SUCCEEDED(encoder->Initialize(stream,WICBitmapEncoderNoCache)),"PNG encoder initialized");
    check(SUCCEEDED(encoder->CreateNewFrame(&frame,&properties)) && SUCCEEDED(frame->Initialize(properties)) && SUCCEEDED(frame->SetSize(w,h)),"PNG frame sized");
    WICPixelFormatGUID format=GUID_WICPixelFormat32bppBGRA;check(SUCCEEDED(frame->SetPixelFormat(&format)) && IsEqualGUID(format,GUID_WICPixelFormat32bppBGRA),"PNG retains exact BGRA pixels");
    check(SUCCEEDED(frame->WritePixels(h,w*4,w*h*4,reinterpret_cast<BYTE *>(const_cast<unsigned *>(pixels.data())))) && SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit()),"PNG saved");
    if(properties)properties->Release();frame->Release();encoder->Release();stream->Release();factory->Release();
}
// Isolate the production portrait quad so focus dim and shadow do not alter
// the original circular-mask expectation (Claude 2026-10-28).
static void portrait_mask_frame(ID3D11Device *device,ID3D11DeviceContext *context,ID3D11Texture2D *back){
    using namespace briefing_overlay;
    ID3D11RenderTargetView *target=nullptr;check(SUCCEEDED(device->CreateRenderTargetView(back,nullptr,&target)),"isolated portrait target");
    PipelineState saved(context);drawing_context=context;
    context->OMSetRenderTargets(1,&target,nullptr);context->OMSetBlendState(blend,nullptr,~0u);context->OMSetDepthStencilState(depth,0);
    context->RSSetState(raster_state);context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);context->IASetInputLayout(nullptr);
    context->VSSetShader(vs,nullptr,0);context->PSSetShader(ps,nullptr,0);context->PSSetSamplers(0,1,&sampler);context->PSSetConstantBuffers(0,1,&constants);
    quad(head_rect(head),1,0,0,44,1,portrait_view);drawing_context=nullptr;target->Release();
}
struct FakeDevice {void **table;DWORD type;bool info_ok=true;unsigned info_calls=0;};
static HRESULT STDMETHODCALLTYPE fake_info(IDirectInputDevice8W *p,LPDIDEVCAPS info){auto *f=reinterpret_cast<FakeDevice *>(p);++f->info_calls;if(!f->info_ok || info->dwSize!=sizeof(DIDEVCAPS))return E_FAIL;info->dwDevType=f->type;return S_OK;}
static HRESULT STDMETHODCALLTYPE fake_state(IDirectInputDevice8W *,DWORD,LPVOID){return S_OK;}
static HRESULT STDMETHODCALLTYPE fake_data(IDirectInputDevice8W *,DWORD,LPDIDEVICEOBJECTDATA,LPDWORD,DWORD){return DI_BUFFEROVERFLOW;}
static HRESULT STDMETHODCALLTYPE fake_state_other(IDirectInputDevice8W *,DWORD,LPVOID){return S_FALSE;}
static unsigned steam_state_calls,steam_data_calls;
static DWORD steam_state_bytes,steam_data_bytes,steam_data_flags;
static HRESULT STDMETHODCALLTYPE steam_state(IDirectInputDevice8W *,DWORD bytes,LPVOID output){
    ++steam_state_calls;steam_state_bytes=bytes;
    auto *state=static_cast<DIMOUSESTATE2 *>(output);state->lX=37;state->lY=-19;state->lZ=120;state->rgbButtons[0]=0x80;state->rgbButtons[1]=0x81;
    return S_FALSE;
}
static HRESULT STDMETHODCALLTYPE steam_data(IDirectInputDevice8W *,DWORD bytes,LPDIDEVICEOBJECTDATA output,LPDWORD count,DWORD flags){
    ++steam_data_calls;steam_data_bytes=bytes;steam_data_flags=flags;
    if(*count<3)return E_FAIL;*count=3;
    output[0].dwOfs=DIMOFS_Z;output[1].dwOfs=DIMOFS_BUTTON0;output[2].dwOfs=DIMOFS_X;
    for(unsigned i=0;i<3;++i){output[i].dwData=120;output[i].dwTimeStamp=43;output[i].dwSequence=71;}
    return DI_BUFFEROVERFLOW;
}
static HRESULT STDMETHODCALLTYPE later_data(IDirectInputDevice8W *,DWORD,LPDIDEVICEOBJECTDATA,LPDWORD,DWORD){return S_FALSE;}
static BOOL WINAPI failed_mouse_protect(LPVOID,SIZE_T,DWORD,PDWORD){SetLastError(ERROR_ACCESS_DENIED);return FALSE;}
static void *fake_input_table[4]{};static void **fake_input_vtable=fake_input_table;
static FakeDevice created_mouse[2]{};
static unsigned create_mode[2]{},create_calls[2]{},released_com;
static ULONG STDMETHODCALLTYPE fake_com_release(IUnknown *){++released_com;return 1;}
static HRESULT STDMETHODCALLTYPE fake_create_device(void *,REFGUID,void **out,IUnknown *) {
    unsigned kind=create_calls[0]>create_calls[1]?0u:1u;
    *out=create_mode[kind]==6?nullptr:&created_mouse[kind];
    if(create_mode[kind]==5){*out=nullptr;return DIERR_DEVICENOTREG;}
    return S_OK;
}
static HRESULT WINAPI fake_input_create(HINSTANCE,DWORD version,REFIID iid,void **out,IUnknown *) {
    unsigned kind=iid.Data1==0xBF798030?0u:1u;++create_calls[kind];
    check(version==0x0800 && (iid.Data1==0xBF798030 || iid.Data1==0xBF798031),"explicit DI8 version and both real interface IIDs");
    *out=create_mode[kind]==4?nullptr:&fake_input_vtable;
    if(create_mode[kind]==3){*out=nullptr;return E_NOINTERFACE;}
    return S_OK;
}
static void di_stage(unsigned kind,briefing_overlay::DiStage stage){
#ifndef NO_RUNTIME_LOG
    check(briefing_overlay::di_install_details[kind-1][0]==stage,"exact first installation failure/success stage");
#else
    (void)kind;(void)stage;
#endif
}
// Synthetic provider ownership only for fixture functions; other addresses use Windows.
static bool fake_owner_path(void *address,wchar_t (&path)[MAX_PATH]) {
    if(address==reinterpret_cast<void *>(&steam_state) || address==reinterpret_cast<void *>(&steam_data))return briefing_overlay::steam_overlay_path(path);
    if(address!=reinterpret_cast<void *>(&fake_state) && address!=reinterpret_cast<void *>(&fake_state_other) && address!=reinterpret_cast<void *>(&fake_data))return briefing_overlay::mouse_owner_path(address,path);
    if(!GetSystemDirectoryW(path,MAX_PATH))return false;wcscat_s(path,L"\\dinput8.dll");return true;
}
static void directinput_checks(){
    using namespace briefing_overlay;
    void *table[33]{};table[9]=reinterpret_cast<void *>(&fake_state);table[10]=reinterpret_cast<void *>(&fake_data);table[3]=reinterpret_cast<void *>(&fake_info);table[2]=reinterpret_cast<void *>(&fake_com_release);
    auto module=GetModuleHandleW(nullptr);
    const wchar_t *sys=L"C:\\Windows\\System32",*game=L"D:\\Steam\\SAN14\\SAN14CE_KO.exe";
    check(allowed_mouse_path(L"c:\\windows\\system32\\DINPUT8.DLL",sys,game),"2026-10-28: exact system dinput8 path allowed, case insensitive");
    check(allowed_mouse_path(L"D:\\Steam\\SAN14\\SAN14_AI_PreviousInput.dll",sys,game),"game directory PreviousInput chain allowed");
    check(allowed_mouse_path(L"D:\\Steam\\SAN14\\SAN14_ScenarioEditor.dll",sys,game) && !allowed_mouse_path(L"C:\\Other\\SAN14_ScenarioEditor.dll",sys,game),"2026-12-02: game directory scenario editor filter allowed, elsewhere rejected");
    // 사용자 2026-10-28 local22: a basename alone does not establish Steam ownership.
    const wchar_t *trusted_steam=L"C:\\Program Files (x86)\\Steam\\gameoverlayrenderer64.dll";
    check(allowed_mouse_path(L"c:\\program files (x86)\\steam\\GAMEOVERLAYRENDERER64.DLL",sys,game,trusted_steam),"Steam installation's exact overlay path allowed case insensitively");
    check(!allowed_mouse_path(trusted_steam,sys,game),"Steam owner rejected without an independently resolved installation path");
    for(const wchar_t *path:{L"D:\\Steam\\SAN14\\gameoverlayrenderer64.dll",L"C:\\Other\\gameoverlayrenderer64.dll",L"C:\\Program Files (x86)\\Steam\\bin\\gameoverlayrenderer64.dll",L"C:\\Program Files (x86)\\Steam\\gameoverlayrenderer.dll"})
        check(!allowed_mouse_path(path,sys,game,trusted_steam),"same-name foreign overlay, subdirectory and 32-bit overlay stay rejected");
    wchar_t actual_steam[MAX_PATH]{};check(steam_overlay_path(actual_steam),"registered Steam installation has an existing overlay file; no overlay code executed");
    DWORD steam_attributes=GetFileAttributesW(actual_steam);
    check(steam_attributes!=INVALID_FILE_ATTRIBUTES && !(steam_attributes&FILE_ATTRIBUTE_DIRECTORY),"trusted Steam overlay is an actual file");
    for(const wchar_t *path:{L"D:\\Steam\\SAN14\\dinput8.dll",L"D:\\Steam\\SAN14\\SAN14_Convenience.dll",L"D:\\Steam\\SAN14\\SAN14_CombatAI.dll",L"C:\\Other\\dinput8.dll",L"C:\\Windows\\System32\\dinput.dll",L"C:\\Other\\SAN14_AI_PreviousInput.dll"})
        check(!allowed_mouse_path(path,sys,game),"same-name loader, own DLLs and unrelated modules rejected");
    wchar_t slot_owner[MAX_PATH]{};check(mouse_owner_path(table[9],slot_owner) && *slot_owner,"FROM_ADDRESS records actual fixture module path");
    check(!install_mouse_table(table) && table[9]==reinterpret_cast<void *>(&fake_state),"default resolver rejects fixture executable");
    void *bad[33]{};bad[9]=reinterpret_cast<void *>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"GetTickCount"));bad[10]=table[10];
    check(!install_mouse_table(bad,2,&VirtualProtect,&fake_owner_path) && bad[9]!=reinterpret_cast<void *>(&filtered_device_state) && !mouse_slots,"foreign-module originals leave both slots unchanged");
    di_stage(2,di_range_failed);
    check(!install_mouse_table(table,2,&failed_mouse_protect,&fake_owner_path) && table[9]==reinterpret_cast<void *>(&fake_state),"VirtualProtect failure publishes neither slot");di_stage(2,di_protect_failed);
#ifndef NO_RUNTIME_LOG
    check(di_install_details[1][4]==ERROR_ACCESS_DENIED && di_install_details[1][3]==3,"range mask and Win32 protect error retained");
#endif
    check(install_mouse_table(table,2,&VirtualProtect,&fake_owner_path),"both validated provider slots install together");
    FakeDevice mouse{table,DI8DEVTYPE_MOUSE},keyboard{table,DI8DEVTYPE_KEYBOARD},unknown{table,DI8DEVTYPE_MOUSE,false};
    auto get=reinterpret_cast<DeviceState>(table[9]);auto data=reinterpret_cast<DeviceData>(table[10]);
    DIMOUSESTATE2 state{};state.lX=11;state.lY=-12;state.lZ=120;state.rgbButtons[0]=0x80;state.rgbButtons[1]=0x81;
    wheel_block=0;block_buttons=0;get(reinterpret_cast<IDirectInputDevice8W *>(&mouse),sizeof(state),&state);
    check(state.lZ==120 && state.rgbButtons[0]==0x80,"unblocked DirectInput returns original state");
    wheel_block=1;get(reinterpret_cast<IDirectInputDevice8W *>(&mouse),sizeof(state),&state);
    check(!state.lZ && state.rgbButtons[0]==0x80 && state.lX==11 && state.lY==-12,"wheel block clears only mouse lZ");
    block_buttons=1;state.lZ=120;get(reinterpret_cast<IDirectInputDevice8W *>(&mouse),sizeof(DIMOUSESTATE),&state);
    check(!state.lZ && !state.rgbButtons[0] && state.rgbButtons[1]==0x81 && mouse.info_calls==1,"both mouse sizes filter button0 only and cache identity");
    state.lZ=120;state.rgbButtons[0]=0x80;get(reinterpret_cast<IDirectInputDevice8W *>(&keyboard),sizeof(state),&state);
    check(state.lZ==120 && state.rgbButtons[0]==0x80,"shared class vtable never changes keyboard state");
    get(reinterpret_cast<IDirectInputDevice8W *>(&unknown),sizeof(state),&state);check(state.lZ==120,"unknown identification preserves original state");
    DIDEVICEOBJECTDATA events[4]{};events[0].dwOfs=DIMOFS_Z;events[1].dwOfs=DIMOFS_BUTTON0;events[2].dwOfs=DIMOFS_BUTTON1;events[3].dwOfs=DIMOFS_X;
    for(auto &e:events){e.dwData=120;e.dwSequence=7;e.dwTimeStamp=9;}DWORD count=4;
    check(data(reinterpret_cast<IDirectInputDevice8W *>(&mouse),sizeof(events[0]),events,&count,DIGDD_PEEK)==DI_BUFFEROVERFLOW && !events[0].dwData && !events[1].dwData && events[2].dwData==120 && events[3].dwData==120 && count==4 && events[0].dwSequence==7,"buffered wheel/button0 filter preserves HRESULT, count, PEEK and other fields");
    wheel_block=block_buttons=0;events[0].dwData=events[1].dwData=120;data(reinterpret_cast<IDirectInputDevice8W *>(&mouse),sizeof(events[0]),events,&count,0);
    check(events[0].dwData==120 && events[1].dwData==120,"unblocked buffered data unchanged");
    wheel_block=block_buttons=1;data(reinterpret_cast<IDirectInputDevice8W *>(&keyboard),sizeof(events[0]),events,&count,0);
    check(events[0].dwData==120 && events[1].dwData==120,"keyboard buffered data unchanged");
    restore_mouse_filter();check(table[9]==reinterpret_cast<void *>(&fake_state) && table[10]==reinterpret_cast<void *>(&fake_data) && !wheel_block && !block_buttons,"cleanup restores originals and clears flags");mouse_identity_count=0;
    table[9]=reinterpret_cast<void *>(&steam_state);table[10]=reinterpret_cast<void *>(&steam_data);
    check(install_mouse_table(table,2,&VirtualProtect,&fake_owner_path) && mouse_tables[0].state==&steam_state && mouse_tables[0].data==&steam_data,"Steam-owned slots accepted and current pointers retained as chain targets");
#ifndef NO_RUNTIME_LOG
    check(!_wcsicmp(di_owner_paths[1][0],actual_steam) && !_wcsicmp(di_owner_paths[1][1],actual_steam),"both diagnostic chain targets retain actual Steam module path");
#endif
    state={};wheel_block=block_buttons=1;
    check(filtered_device_state(reinterpret_cast<IDirectInputDevice8W *>(&mouse),sizeof(state),&state)==S_FALSE && steam_state_calls==1 && steam_state_bytes==sizeof(state),"GetDeviceState calls saved Steam wrapper once with original ABI and HRESULT");
    check(!state.lZ && !state.rgbButtons[0] && state.lX==37 && state.lY==-19 && state.rgbButtons[1]==0x81,"filter changes Steam-returned wheel/button only, retaining movement and other buttons");
    count=4;
    check(filtered_device_data(reinterpret_cast<IDirectInputDevice8W *>(&mouse),sizeof(events[0]),events,&count,DIGDD_PEEK)==DI_BUFFEROVERFLOW && steam_data_calls==1 && steam_data_bytes==sizeof(events[0]) && steam_data_flags==DIGDD_PEEK,"GetDeviceData calls Steam once with original byte size, PEEK flags and HRESULT");
    check(count==3 && !events[0].dwData && !events[1].dwData && events[2].dwData==120 && events[0].dwTimeStamp==43 && events[0].dwSequence==71,"buffer filter preserves Steam count, metadata and other events");
    restore_mouse_filter();check(table[9]==reinterpret_cast<void *>(&steam_state) && table[10]==reinterpret_cast<void *>(&steam_data),"normal removal restores Steam chain instead of bypassing it to a system export");
    for(unsigned changed:{1u,2u,3u}){
        check(install_mouse_table(table,2,&VirtualProtect,&fake_owner_path),"Steam chain reinstalled for per-slot competing-owner test");
        if(changed&1)table[9]=reinterpret_cast<void *>(&fake_state_other);
        if(changed&2)table[10]=reinterpret_cast<void *>(&later_data);
#ifndef NO_RUNTIME_LOG
        auto restored_before=di_restore_counts[0],changed_before=di_restore_counts[1];
#endif
        restore_mouse_filter();
        check(table[9]==reinterpret_cast<void *>(changed&1?&fake_state_other:&steam_state) && table[10]==reinterpret_cast<void *>(changed&2?&later_data:&steam_data),"removal detects overwritten slots independently and leaves every newer owner unchanged");
#ifndef NO_RUNTIME_LOG
        unsigned foreign=(changed&1?1u:0u)+(changed&2?1u:0u);
        check(di_restore_counts[0]==restored_before+2-foreign && di_restore_counts[1]==changed_before+foreign,"diagnostics distinguish restored slots and skipped competing owners");
#endif
        table[9]=reinterpret_cast<void *>(&steam_state);table[10]=reinterpret_cast<void *>(&steam_data);
    }
    table[9]=reinterpret_cast<void *>(&fake_state);table[10]=reinterpret_cast<void *>(&fake_data);
    // 사용자 2026-10-28 설계 전환 3단계: A/W and every installation gate.
    install_mouse_provider(nullptr,nullptr);di_stage(1,di_no_proxy);di_stage(2,di_no_proxy);
    install_mouse_provider(module,nullptr);di_stage(1,di_no_export);di_stage(2,di_no_export);
    fake_input_table[2]=reinterpret_cast<void *>(&fake_com_release);fake_input_table[3]=reinterpret_cast<void *>(&fake_create_device);
    void *other[33]{};memcpy(other,table,sizeof(table));other[9]=reinterpret_cast<void *>(&fake_state_other);
    created_mouse[0]={table,DI8DEVTYPE_MOUSE};created_mouse[1]={other,DI8DEVTYPE_MOUSE};
    for(unsigned failure:{3u,4u,5u,6u}) {
        create_calls[0]=create_calls[1]=0;create_mode[0]=create_mode[1]=failure;
        install_mouse_provider(module,&fake_input_create,&fake_owner_path);di_stage(1,static_cast<DiStage>(failure));di_stage(2,static_cast<DiStage>(failure));
        check(!mouse_slots,"failed A/W create never publishes a device wrapper");
#ifndef NO_RUNTIME_LOG
        if(failure==3)check(di_install_details[0][1]==static_cast<unsigned long>(E_NOINTERFACE) && di_install_details[1][1]==static_cast<unsigned long>(E_NOINTERFACE),"A/W DirectInput8Create HRESULTs retained exactly");
        if(failure==5)check(di_install_details[0][2]==static_cast<unsigned long>(DIERR_DEVICENOTREG) && di_install_details[1][2]==static_cast<unsigned long>(DIERR_DEVICENOTREG),"A/W CreateDevice HRESULTs retained exactly");
#endif
    }
    create_calls[0]=create_calls[1]=0;create_mode[0]=3;create_mode[1]=0;
    install_mouse_provider(module,&fake_input_create,&fake_owner_path);di_stage(1,di_create_failed);di_stage(2,di_installed);
    check(create_calls[0]==1 && create_calls[1]==1 && mouse_interface_success==2,"A failure still attempts W, retaining partial success");restore_mouse_filter();
    create_calls[0]=create_calls[1]=0;create_mode[0]=create_mode[1]=0;
    install_mouse_provider(module,&fake_input_create,&fake_owner_path);di_stage(1,di_installed);di_stage(2,di_installed);
    check(mouse_interface_success==3 && mouse_tables[0].device && mouse_tables[1].device,"distinct A/W tables retain independent originals and COM lifetimes");
    void *third[33]{};third[9]=reinterpret_cast<void *>(&fake_state);third[10]=reinterpret_cast<void *>(&fake_data);
    check(!install_mouse_table(third,1,&VirtualProtect,&fake_owner_path) && third[9]==reinterpret_cast<void *>(&fake_state),"bounded table registry cannot overwrite either installed interface");di_stage(1,di_table_full);
    state.lZ=120;wheel_block=1;
    check(filtered_device_state(reinterpret_cast<IDirectInputDevice8W *>(&created_mouse[0]),sizeof(state),&state)==S_OK && !state.lZ,"A device filters via its own original ABI");
    state.lZ=120;check(filtered_device_state(reinterpret_cast<IDirectInputDevice8W *>(&created_mouse[1]),sizeof(state),&state)==S_FALSE && !state.lZ,"W device dispatches its different original");
    unsigned releases=released_com;restore_mouse_filter();check(released_com==releases+4 && table[9]==reinterpret_cast<void *>(&fake_state) && other[9]==reinterpret_cast<void *>(&fake_state_other),"both tables restore before releasing all four owned COM references");
    created_mouse[1].table=table;create_calls[0]=create_calls[1]=0;
    install_mouse_provider(module,&fake_input_create,&fake_owner_path);
    check(mouse_interface_success==3 && mouse_tables[0].table==table && !mouse_tables[1].table && mouse_tables[0].state==&fake_state,"shared A/W vtable patches once and never saves our wrapper as original");restore_mouse_filter();
    // Native OS provider only, in this fixture process; never loads the game/proxy.
    wchar_t system_path[MAX_PATH]{};check(GetSystemDirectoryW(system_path,MAX_PATH)!=0,"system provider directory");wcscat_s(system_path,L"\\dinput8.dll");
    HMODULE system=LoadLibraryExW(system_path,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    check(system!=nullptr,"system DirectInput loads in isolated fixture");
    auto create=reinterpret_cast<InputCreate>(GetProcAddress(system,"DirectInput8Create"));
    check(create!=nullptr,"native system DirectInput8Create exists");install_mouse_provider(system,create);
    check(mouse_interface_success==3,"native system A/W create, mouse device, module ranges and publication all pass");di_stage(1,di_installed);di_stage(2,di_installed);
    restore_mouse_filter();FreeLibrary(system);
    mouse_attempts=0;mouse_retry_at=0;
    check(begin_mouse_attempt(500) && mouse_attempts==1,"first installation attempt runs once");
    check(!begin_mouse_attempt(1499) && mouse_attempts==1,"failed provider does not retry COM every Present");
    check(begin_mouse_attempt(1500) && begin_mouse_attempt(2500) && !begin_mouse_attempt(3500) && mouse_attempts==3,"failed startup retries after one second and stops at three attempts");
    mouse_attempts=0;mouse_retry_at=0;mouse_interface_success=3;
    check(!begin_mouse_attempt(4500) && !mouse_attempts,"both installed interfaces prevent further COM work");
    mouse_interface_success=0;mouse_attempts=3;
}
static void pipeline_equal(const briefing_overlay::PipelineState &a,const briefing_overlay::PipelineState &b){
    check(!memcmp(a.targets,b.targets,sizeof(a.targets)) && a.dsv==b.dsv,"all eight render targets and depth view restored");
    check(a.blend_state==b.blend_state && a.mask==b.mask && !memcmp(a.factors,b.factors,sizeof(a.factors)),"blend state, factors and sample mask restored");
    check(a.depth_state==b.depth_state && a.stencil==b.stencil,"depth/stencil state and reference restored");
    check(a.rs==b.rs && a.viewport_count==b.viewport_count && !memcmp(a.viewports,b.viewports,sizeof(a.viewports)) && a.scissor_count==b.scissor_count && !memcmp(a.scissors,b.scissors,sizeof(a.scissors)),"rasterizer, all viewports and scissors restored");
    check(a.layout==b.layout && a.topology==b.topology,"input layout and topology restored");
    check(a.vertex==b.vertex && a.pixel==b.pixel && a.vn==b.vn && a.pn==b.pn && !memcmp(a.vc,b.vc,sizeof(a.vc)) && !memcmp(a.pc,b.pc,sizeof(a.pc)),"Claude 2026-10-28: 인터페이스 없는 셰이더의 클래스 인스턴스는 0이 정상; VS/PS restore actual counts and pointers");
    check(a.geometry==b.geometry && a.hull==b.hull && a.domain==b.domain && a.gn==b.gn && a.hn==b.hn && a.dn==b.dn,"GS/HS/DS bindings restored");
    check(a.vbuffer==b.vbuffer && a.pbuffer==b.pbuffer && a.resource==b.resource && a.sample==b.sample,"VS/PS buffer0, PS SRV0 and sampler0 restored");
}
// s63c (2026-12-16): the report reaches the overlay from SAN14F_advisor.dll through advisor_overlay_bridge.h. Nothing of the model may be
// lost on the way, an unchanged model is not copied again, and a refused one is sent again.
static briefing_overlay::Model bridge_model() {
    briefing_overlay::Model m;
    m.adviser=L"제갈량";m.title=L"보고";m.body=L"본문\n둘째 줄";m.note=L"알림";m.unread=1;m.page=2;m.pages=3;m.generation=4;m.tickets=5;m.offers=6;m.offer_kind=1;
    m.collecting=m.open=m.city_list=m.offer=m.advice=m.settings=m.report=m.kinds=m.log_view=true;m.names={L"업",L"",L"허창"};m.cities={L"낙양"};m.selected=7;
    m.tabs={L"전체",L"로그"};m.facts={L"금\t100"};m.records={L"1일\t전투\t승리",L"2일\t내정\t완료"};m.detail_title=L"상세";m.detail_caption=L"전투, 1일";m.detail_body=L"긴 글";m.every_tab=-2;
    briefing_overlay::ReportRow a,b;a.name=L"조조";a.summary=L"출진";a.day=L"3일";a.detail=L"자세히";a.topic=L"전투";a.chips={{L"+10",1},{L"",2}};a.person=12;a.unread=a.named=a.place=a.header=true;
    b.name=L"유비";b.chips={{L"-5",2}};m.rows={a,b,briefing_overlay::ReportRow{}};
    return m;
}
static unsigned bridge_full,bridge_same;static bool bridge_refuse;
static bool __cdecl bridge_publish(const advisor_overlay_bridge::ModelView *next,bool show,bool accepted) {
    ++(next?bridge_full:bridge_same);
    return !bridge_refuse && advisor_overlay_bridge::overlay->publish(next,show,accepted);
}
static void bridge_checks() {
    using namespace briefing_overlay;namespace B=advisor_overlay_bridge;
    check(B::overlay && B::overlay->size==sizeof(B::Overlay),"overlay table bound at load");
    const B::Overlay &t=*B::overlay;
    check(t.start==&unified_overlay::install && t.available==&available && t.is_visible==&is_visible && t.forget==&forget && t.set_extended==&set_extended &&
          t.progress_flags==&progress_flags && t.player_context==&player_context && t.mask_report==&mask_report && t.set_duel==&set_duel && t.captured==&captured &&
          t.offer_face==&offer_face && t.offer_face_pixels==&offer_face_pixels && t.offer_row_face==&offer_row_face && t.offer_row_face_pixels==&offer_row_face_pixels &&
          t.row_face_ready==&row_face_ready && t.row_face_busy==&row_face_busy && t.row_view_first==&row_view_first && t.forget_row_faces==&forget_row_faces,"every table entry is the function of its name");
    const Model whole=bridge_model();Model back;B::Flat flat;
    B::rebuild(*B::flatten(whole,flat),back);check(fields(back)==fields(whole),"a full model crosses unchanged");
    B::rebuild(*B::flatten(Model{},flat),back);check(fields(back)==fields(Model{}),"an empty model clears what the last one left");
    using Change=void (*)(Model &);
    const Change changes[]={[](Model &m){m.adviser+=L"x";},[](Model &m){m.title+=L"x";},[](Model &m){m.body+=L"x";},[](Model &m){m.note+=L"x";},[](Model &m){++m.unread;},[](Model &m){++m.page;},
        [](Model &m){++m.pages;},[](Model &m){++m.generation;},[](Model &m){++m.tickets;},[](Model &m){++m.offers;},[](Model &m){++m.offer_kind;},[](Model &m){m.collecting=false;},
        [](Model &m){m.open=false;},[](Model &m){m.city_list=false;},[](Model &m){m.offer=false;},[](Model &m){m.advice=false;},[](Model &m){m.settings=false;},[](Model &m){m.names.pop_back();},
        [](Model &m){m.cities[0]=L"";},[](Model &m){m.report=false;},[](Model &m){m.kinds=false;},[](Model &m){++m.selected;},[](Model &m){m.tabs.push_back(L"새");},[](Model &m){m.facts.clear();},
        [](Model &m){m.records[1]+=L"x";},[](Model &m){m.rows.pop_back();},[](Model &m){m.detail_title+=L"x";},[](Model &m){m.detail_caption+=L"x";},[](Model &m){m.detail_body+=L"x";},
        [](Model &m){++m.every_tab;},[](Model &m){m.log_view=false;},[](Model &m){m.estate=false;},[](Model &m){m.rows[0].name+=L"x";},[](Model &m){m.rows[0].summary+=L"x";},[](Model &m){m.rows[0].day+=L"x";},
        [](Model &m){m.rows[0].detail+=L"x";},[](Model &m){m.rows[0].topic+=L"x";},[](Model &m){m.rows[0].chips.pop_back();},[](Model &m){++m.rows[0].person;},[](Model &m){m.rows[0].unread=false;},
        [](Model &m){m.rows[0].named=false;},[](Model &m){m.rows[0].place=false;},[](Model &m){m.rows[0].header=false;},[](Model &m){m.rows[1].chips[0].text+=L"x";},[](Model &m){++m.rows[1].chips[0].tone;}};
    check(sizeof(changes)/sizeof(*changes)==std::tuple_size_v<decltype(fields(whole))>+std::tuple_size_v<decltype(fields(ReportRow{}))>+std::tuple_size_v<decltype(fields(ReportChip{}))>,"one change per field");
    B::Overlay counted=t;counted.publish=&bridge_publish;
    for(const Change change:changes) {
        auto sender=std::make_unique<B::Sender>();bridge_full=bridge_same=0;
        sender->send(counted,whole,true,false);sender->send(counted,whole,true,false);check(bridge_full==1 && bridge_same==1,"an unchanged model is not copied again");
        Model next=whole;change(next);sender->send(counted,next,true,false);
        check(bridge_full==2 && fields(handed_over)==fields(next),"a change in any one field is handed over");
    }
    auto sender=std::make_unique<B::Sender>();bridge_full=bridge_same=0;Model shut=whole;shut.open=false;shut.collecting=false;
    sender->send(counted,shut,true,false);check(is_visible() && fields(model)==fields(shut),"the overlay shows the model it was handed");
    sender->send(counted,shut,false,false);check(!is_visible() && bridge_same==1,"hiding the same model copies nothing");
    bridge_refuse=true;Model other=shut;other.unread=99;sender->send(counted,other,true,false);bridge_refuse=false;
    check(model.unread==shut.unread,"a refused model changes nothing");
    sender->send(counted,other,true,false);check(bridge_full==3 && model.unread==99,"and is handed over again at the next frame");
    B::ModelView wrong=*B::flatten(whole,flat);wrong.size-=8;check(!t.publish(&wrong,true,false) && model.unread==99,"a view of another build is refused");
    t.toast(L"알림");check(messages.text()==L"알림" && t.available()==available(),"toast text crosses");
    t.start();check(unified_overlay::starts==1,"the report starts the shared overlay");
    const float rect[4]={1,2,3,4};t.request_portrait(rect,77);check(source_revision==77 && source.x==1 && source.y==2 && source.w==3 && source.h==4,"portrait rectangle order");
    unsigned generation=0;post_input(8,5);check(t.take(&generation)==8 && generation==5 && t.take(&generation)==0,"an input and its generation cross once");
}
// 2026-12-18 skins: the page, the pictures, the colours and what happens without the file. Writes advisor_skin_<n>.png (the report view with
// every skin) and advisor_skin_page_<n>.png for looking at.
static briefing_overlay::Model skin_report;
static void skins_checks(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,ID3D11Texture2D *readback,const D3D11_TEXTURE2D_DESC &desc) {
    using namespace briefing_overlay;
    std::vector<unsigned> scene(1920*1080),shot(1920*1080);
    for(int y=0;y<1080;++y)for(int x=0;x<1920;++x)scene[static_cast<size_t>(y)*1920+x]=0xff000000u|static_cast<unsigned>(70+(x*7+y*3)%60)<<16|static_cast<unsigned>(100+(x+y)%50)<<8|60u;
    auto frame=[&]{c->UpdateSubresource(back,0,nullptr,scene.data(),1920*4,0);draw(d,c,back,desc);};
    auto grab=[&]{D3D11_MAPPED_SUBRESOURCE at{};c->CopyResource(readback,back);check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&at)),"skin preview mapped");
        for(unsigned y=0;y<1080;++y)memcpy(shot.data()+static_cast<size_t>(y)*1920,static_cast<unsigned char *>(at.pData)+static_cast<size_t>(y)*at.RowPitch,1920*4);c->Unmap(readback,0);};
    auto settle=[&](const Model &m){   // the loader thread, then the frame that takes the picture
        for(int i=0;i<500;++i){publish(m,true);frame();AcquireSRWLockShared(&skin_loader.lock);const bool idle=!skin_loader.busy && !skin_loader.ready;ReleaseSRWLockShared(&skin_loader.lock);if(idle)break;Sleep(10);}
        publish(m,true);opened_at=GetTickCount64()-300;frame();grab();
    };
    namespace S=advisor_skins;
    check(S::kCount==12 && S::kSkins[0].name==std::wstring(L"기본"),"기본 and eleven pictures");
    {const S::Palette p=S::palette(0);check(p.panel_fill==look::kPanelFill && p.inset==look::kInset && p.text==look::kText && p.table_head==look::kGold && p.card_top==look::kHeaderFill && p.card_bottom==look::kButtonFill && p.names[5]==look::kNames[5],"기본 has the colours of look::");}
    auto luma=[](unsigned v){return ((v>>16)&255)*.299+((v>>8)&255)*.587+(v&255)*.114;};
    for(unsigned i=1;i<S::kCount;++i){const S::Palette p=S::palette(i);const bool light=S::kSkins[i].light;bool apart=true;
        for(unsigned v:{p.text,p.title,p.dim,p.dimmer,p.positive,p.negative,p.gold})apart=apart && (light?luma(v)<110:luma(v)>110);
        for(unsigned v:p.names)apart=apart && (light?luma(v)<110:luma(v)>110);check(apart,"words are dark on a bright skin and bright on a dark one");}
    player_context(true);head=HeadMotion{};hover=armed=0;scrolling.reset();detail_scroll.reset();
    const Rect panel=panel_rect(head.x);
    // the info bar's four buttons stand side by side, [스킨 설정] at the right end
    check(control(14,panel).x==panel.x+panel.w-160 && control(7,panel).x+120==control(14,panel).x && control(8,panel).x+120==control(7,panel).x && control(13,panel).x+120==control(8,panel).x && control(14,panel).w==112,"수집 설정, 군사 제안, 부동산 개발, 스킨 설정 in one line");
    Model m=skin_report;m.open=true;m.generation=900;
    settle(m);check(!skin_shown && !skin_view,"no skin: no picture is read");const auto plain=shot;
    check(widget(control(14,panel,info_drop(m)).x+50,control(14,panel,info_drop(m)).y+10,true)==14,"[스킨 설정] is its own hit target");
    png(L"advisor_skin_0.png",shot,1920,1080);
    {   // report1220-4 (user 2026-12-20 「부동산개발 체크안하면 군사보고에서도 빼는걸로하자」): no button, no hit target, no gap
        Model bare=m;bare.estate=false;++bare.generation;settle(bare);
        const float drop=info_drop(bare);const Rect seven=control(7,panel,drop),eight=button_place(bare,8,panel,drop),thirteen=button_place(bare,13,panel,drop);
        check(!button_shown(bare,7) && button_shown(m,7),"부동산 개발 is offered only with its switch");
        check(eight.x==seven.x && thirteen.x+120==eight.x && button_place(bare,14,panel,drop).x==control(14,panel,drop).x,"the two left buttons close the gap");
        check(widget(eight.x+50,eight.y+10,true)==8 && widget(thirteen.x+50,thirteen.y+10,true)==13 && widget(control(13,panel,drop).x+50,thirteen.y+10,true)!=13,"the hit targets moved with them");
        check(shot!=plain,"the picture changed");png(L"advisor_no_estate.png",shot,1920,1080);
        ++m.generation;m.generation+=2;settle(m);
    }
    for(unsigned i=1;i<S::kCount;++i) {
        m.skin=i;const auto before=raster_calls;settle(m);
        check(skin_shown==i && painted_skin==i && skin_view && raster_calls>before,"the chosen picture is on the window");
        check(shot!=plain,"the picture changes the window");
        wchar_t name[64];swprintf_s(name,L"advisor_skin_%u.png",i);png(name,shot,1920,1080);
        const auto still=raster_calls;for(int k=0;k<10;++k){hover=k%2?1001:14;frame();}hover=0;check(raster_calls==still,"hover reuses the rasters with a skin");
    }
    {   // the picture stays still while the rows scroll: compare a pixel column left of every word (row-local x 1..3 has none)
        Model bare=m;bare.skin=9;for(auto &r:bare.rows){r.unread=false;}bare.selected=~0u;bare.detail_title.clear();bare.detail_caption.clear();bare.detail_body.clear();bare.records.clear();
        settle(bare);const auto top=shot;const Rect rows=rows_rect(panel,report_tabs(bare));
        scrolling.shown=scrolling.target=kRowPitch*2;publish(bare,true);frame();grab();bool same=true;
        for(int y=static_cast<int>(rows.y)+4;y<static_cast<int>(rows.y+rows.h)-4;++y)for(int x=static_cast<int>(rows.x)+1;x<static_cast<int>(rows.x)+4;++x){const unsigned a=top[static_cast<size_t>(y)*1920+x],b=shot[static_cast<size_t>(y)*1920+x];
            for(int shift=0;shift<24;shift+=8)same=same && std::abs(static_cast<int>((a>>shift)&255)-static_cast<int>((b>>shift)&255))<=2;}
        check(same,"two rows of scrolling move the words, not the picture");scrolling.reset();
        LARGE_INTEGER t0,t1,hz;QueryPerformanceFrequency(&hz);QueryPerformanceCounter(&t0);raster(c,bare,Layer::Body);raster(c,bare,Layer::Detail);raster(c,bare,Layer::Chrome);QueryPerformanceCounter(&t1);const double with=(t1.QuadPart-t0.QuadPart)*1000.0/hz.QuadPart;
        const unsigned keep=skin_shown;skin_shown=0;QueryPerformanceCounter(&t0);raster(c,bare,Layer::Body);raster(c,bare,Layer::Detail);raster(c,bare,Layer::Chrome);QueryPerformanceCounter(&t1);skin_shown=keep;painted_content=~0u;
        fprintf(stderr,"skin raster ms: with %.1f, without %.1f\n",with,(t1.QuadPart-t0.QuadPart)*1000.0/hz.QuadPart);
    }
    Model page=m;page.skins=page.city_list=true;page.title=L"보고 창의 배경";page.cities.clear();for(const auto &each:S::kSkins)page.cities.push_back(each.name);
    for(unsigned i:{0u,1u,9u}){
        page.skin=i;settle(page);check(skin_loader.thumbs_ready && max_scroll==0,"twelve pictures fit the body without scrolling");
        wchar_t name[64];swprintf_s(name,L"advisor_skin_page_%u.png",i);png(name,shot,1920,1080);
        for(unsigned k=0;k<S::kCount;++k){const Rect cell=skin_cell(panel,k);check(cell.x>=body_rect(panel).x && cell.y+cell.h<=body_rect(panel).y+body_rect(panel).h+.5f && widget(cell.x+cell.w/2,cell.y+60,true)==100+static_cast<int>(k),"each picture is its own hit target inside the body");}
        for(unsigned id:kButtons){const Rect b=control(id,panel);const int got=widget(b.x+b.w/2,b.y+b.h/2,true);check((got==static_cast<int>(id))==(id==2 || id==14),"the page shows only × and 보고로");}
    }
    {   // a picture drawn at its hit cell: the first pixel row of skin 1's small picture
        const Rect cell=skin_cell(panel,1);const unsigned want=skin_loader.thumbs[S::kThumbW*80+120],got=shot[(static_cast<size_t>(cell.y)+kSkinPictureY+80)*1920+static_cast<size_t>(cell.x)+kSkinPictureX+120];
        bool near_it=true;for(int shift=0;shift<24;shift+=8)near_it=near_it && std::abs(static_cast<int>((want>>shift)&255)-static_cast<int>((got>>shift)&255))<=2;check(near_it,"the small picture stands at its hit cell");
    }
    m.skin=0;settle(m);
    {bool same=true;for(size_t k=0;k<shot.size();++k)same=same && shot[k]==plain[k];check(same && !skin_view,"back to 기본: every pixel as before");}
    release_device();skin_loader.ready=0;m.skin=3;settle(m);settle(m);check(skin_shown==3,"a lost device reads the picture again");
    m.skin=0;settle(m);const wchar_t *kept=skin_pack;skin_pack=L"no_such_file.bin";skin_loader.path[0]=0;m.skin=5;settle(m);
    {bool same=true;for(size_t k=0;k<shot.size();++k)same=same && shot[k]==plain[k];check(same && skin_loader.failed==(1u<<5),"a missing file draws 기본, asked once");}
    skin_pack=kept;skin_loader.path[0]=0;skin_loader.failed=0;m.skin=77;settle(m);check(!skin_shown,"an unknown number is 기본");
    m.open=false;m.skin=0;publish(m,true);
}
// 등용 조언 (hireadv1218): the adviser beside a recruit window.
static void companion_checks(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,ID3D11Texture2D *readback,const D3D11_TEXTURE2D_DESC &desc) {
    using namespace briefing_overlay;
    const Rect side{1120,257,380,590},low{1118,872,786,200};
    for(const Rect area:{side,low})for(float h:{0.0f,72.0f,advisor_companion::beside(area)?200.0f:330.0f}) {
        advisor_companion::Follow f;const Rect room=advisor_companion::head_area(area,h);f.advance(room,false,true,300,300,0);
        for(int i=0;i<600;++i) {   // ten seconds of a pointer that runs all over the list
            const float px=300+200*std::sin(i*.11f),py=560+300*std::sin(i*.037f);const float x=f.x,y=f.y;f.advance(room,false,true,px,py,1/60.0);
            check(f.x>=area.x+44 && f.x<=area.x+area.w-44 && f.y>=area.y+44 && f.y<=area.y+area.h-44,"companion head stays in its area, off the stats");
            check(std::fabs(f.x-x)<60 && std::fabs(f.y-y)<60,"companion head comes late, never jumps");
            if(h==0)continue;
            const Rect b=advisor_companion::box(area,f.x,f.y,h);
            check(b.x>=area.x-.01f && b.x+b.w<=area.x+area.w+.01f && b.y>=area.y-.01f && b.y+b.h<=area.y+area.h+.01f,"companion words stay in the area");
            check(b.x>=f.x+44 || b.x+b.w<=f.x-44 || b.y>=f.y+44,"companion words do not cover the head");
        }
        const float x=f.x,y=f.y;f.advance(room,true,true,area.x+area.w/2,area.y+10,1);check(std::fabs(f.x-x)<.01f && std::fabs(f.y-y)<.01f,"a pointer inside the area finds a head that stands still");
        if(!advisor_companion::beside(area)){for(int i=0;i<200;++i)f.advance(advisor_companion::head_area(area,330),true,true,0,0,1/60.0);check(f.y+54+330<=area.y+area.h+1,"longer words: he goes up to make room");}
    }
    toast(L"지금 화면에 있던 소식");check(needs_draw(),"a usual message waits on the usual head");
    const recruit_advice_bridge::Companion *t=recruit_advice_bridge::companion;check(t && t->size==sizeof(*t) && !companion::needs_draw(),"companion table is set, nothing shown yet");
    recruit_advice_bridge::View v={sizeof(v),{side.x,side.y,side.w,side.h},L"세작을 보내 장료의 정보를 얻어 오겠습니다. 금 200을 주시면 헛걸음할 사람을 몇 명 가려내겠습니다.",5,true};
    std::vector<unsigned> pixels(1920*1080);
    const auto shot=[&](const wchar_t *path){
        const float olive[4]={.16f,.14f,.07f,1};ID3D11RenderTargetView *rt=nullptr;check(SUCCEEDED(d->CreateRenderTargetView(back,nullptr,&rt)),"companion target");c->ClearRenderTargetView(rt,olive);rt->Release();
        t->show(&v);companion::draw(d,c,back,desc);c->CopyResource(readback,back);D3D11_MAPPED_SUBRESOURCE mapped{};check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"companion mapped");
        for(unsigned y=0;y<1080;++y)memcpy(pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,7680);c->Unmap(readback,0);
        if(path)png(path,pixels,1920,1080);
    };
    const auto changed=[&](int x0,int y0,int x1,int y1){unsigned n=0;const unsigned ground=pixels[0];for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x)n+=pixels[static_cast<size_t>(y)*1920+x]!=ground;return n;};
    shot(nullptr);check(companion::needs_draw() && !needs_draw() && is_visible(),"while he stands there the usual head waits");
    check(changed(1120,257,1500,847)>5000 && changed(0,0,1110,1080)==0,"words in the area, nothing over the list");
    check(companion::typing.shown()<10,"words start from the first letter");
    HWND hwnd=CreateWindowExW(0,L"STATIC",L"",WS_POPUP,0,0,1920,1080,nullptr,nullptr,nullptr,nullptr);
    RECT client{};GetClientRect(hwnd,&client);
    const auto at=[&](Rect r){return MAKELPARAM(static_cast<int>((r.x+r.w/2)*client.right/1920),static_cast<int>((r.y+r.h/2)*client.bottom/1080));};
    const LPARAM yes=at(advisor_companion::button(companion::shown_box,true)),no=at(advisor_companion::button(companion::shown_box,false)),outside=MAKELPARAM(100,400);
    LPARAM words=at({companion::shown_box.x,companion::shown_box.y,companion::shown_box.w,60});
    check(!companion::input(hwnd,WM_LBUTTONDOWN,0,outside) && !companion::input(hwnd,WM_LBUTTONUP,0,outside) && !input(hwnd,WM_LBUTTONDOWN,0,MAKELPARAM(74,1000)),"list clicks pass to the game");
    check(companion::input(hwnd,WM_LBUTTONDOWN,0,words) && companion::input(hwnd,WM_LBUTTONUP,0,words) && companion::typing.done() && !t->take(5),"a click on the words shows them all");
    shot(L"recruit_advice_offer.png");
    check(companion::input(hwnd,WM_LBUTTONDOWN,0,yes) && flag(&block_buttons) && companion::input(hwnd,WM_LBUTTONUP,0,yes) && !t->take(4),"the answer belongs to its words");
    check(companion::input(hwnd,WM_LBUTTONDOWN,0,yes) && companion::input(hwnd,WM_LBUTTONUP,0,yes) && t->take(5)==1 && !t->take(5),"accept comes back once");
    check(companion::input(hwnd,WM_LBUTTONDOWN,0,no) && companion::input(hwnd,WM_LBUTTONUP,0,no) && t->take(5)==2,"decline comes back");
    check(companion::input(hwnd,WM_LBUTTONDOWN,0,yes),"press");v.serial=6;v.text=L"장료. 의리가 두터운 사람입니다. 충성이 91 이하로 떨어져야 말을 들을 것입니다. 지금은 95입니다.";v.buttons=false;
    shot(nullptr);check(companion::typing.shown()<10 && companion::state.text==v.text,"new words take the place at once");
    companion::input(hwnd,WM_LBUTTONUP,0,yes);check(!t->take(5) && !t->take(6),"a press on old words does not answer the new ones");
    companion::typing.finish();shot(L"recruit_advice_target.png");
    v.area[0]=low.x;v.area[1]=low.y;v.area[2]=low.w;v.area[3]=low.h;v.serial=7;v.buttons=true;v.text=L"세작이 돌아왔습니다. 어둡게 칠한 18명은 가도 소용없습니다. 금 800을 더 주시면 누가 가야 하는지 밝혀내겠습니다.";
    companion::follow.placed=false;shot(nullptr);companion::typing.finish();shot(L"recruit_advice_low.png");
    check(changed(0,0,1110,1080)==0 && changed(1112,0,1920,866)==0,"the low place covers neither the list nor the buttons");
    t->hide();check(!companion::needs_draw() && needs_draw() && !flag(&block_buttons),"closed: gone at once, the usual head is back");
    t->show(&v);Sleep(450);check(!companion::needs_draw(),"gone by itself when nobody asks for him any more");t->hide();
    DestroyWindow(hwnd);InterlockedExchange(&visible,0);InterlockedExchange(&toast_only,0);messages.clear();
}
int main() {
    using namespace briefing_overlay;
    directinput_checks();
    check(SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)),"fixture COM for PNG export");
    ID3D11Device *d=nullptr;ID3D11DeviceContext *c=nullptr;D3D_FEATURE_LEVEL level;
    check(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&d,&level,&c)),"offscreen WARP device, no game or window");
    D3D11_TEXTURE2D_DESC desc{};desc.Width=1920;desc.Height=1080;desc.MipLevels=desc.ArraySize=1;desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;desc.SampleDesc.Count=1;desc.BindFlags=D3D11_BIND_RENDER_TARGET;
    ID3D11Texture2D *back=nullptr;check(SUCCEEDED(d->CreateTexture2D(&desc,nullptr,&back)),"synthetic back buffer created");
    std::vector<unsigned> pixels(1920*1080,0xff63877cu);
    // User 2026-10-26: the real backbuffer can have useful RGB and zero alpha.
    for(unsigned y=10;y<98;++y)for(unsigned x=10;x<98;++x)pixels[y*1920+x]=0x00d5ba84u;
    // A clearly synthetic portrait stand-in. The shipped mod captures the
    // original adviser face node; this fixture never loads or runs the game.
    for(unsigned y=24;y<62;++y)for(unsigned x=36;x<72;++x)pixels[y*1920+x]=0x0034485fu;
    for(unsigned y=100;y<188;++y)for(unsigned x=10;x<98;++x)pixels[y*1920+x]=0;
    auto scene=pixels;
    c->UpdateSubresource(back,0,nullptr,pixels.data(),1920*4,0);
    ID3D11RenderTargetView *original_target=nullptr;check(SUCCEEDED(d->CreateRenderTargetView(back,nullptr,&original_target)),"fixture render target");c->OMSetRenderTargets(1,&original_target,nullptr);
    D3D11_VIEWPORT original_viewport{5,7,733,511,0,1};c->RSSetViewports(1,&original_viewport);c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP);
    Model m;m.adviser=L"제갈량";m.title=L"뜻밖의 수확 · 3건";m.body=L"발견한 금 합계 1,000\n\n• 유비  ·  200\n• 관우  ·  300\n• 조운  ·  500";m.unread=7;m.open=true;m.generation=1;m.pages=4;
    m.names={L"유비",L"관우",L"조운"};
    auto frame=[&](){c->UpdateSubresource(back,0,nullptr,scene.data(),1920*4,0);draw(d,c,back,desc);};
    progress_flags(true,true);publish(m,true);opened_at=GetTickCount64()-300;
    request_portrait({-146,708,484,512},1);frame();
    check(available() && !captured(1),"invalid or unavailable original portrait cannot block the entire inbox renderer");
    check(avatar_view!=nullptr && panel_view!=nullptr,"visible fallback avatar and bubble exist before native portrait capture");
    portrait_attempt_at=0;request_portrait({10,100,88,88},1);frame();
    check(!captured(1) && avatar_view && flag(&portrait_requested),"black source is rejected and fallback remains visible for retry");
    for(int attempt=0;attempt<30 && portrait_staging;++attempt){c->Flush();Sleep(2);frame();}
    auto maps_before=portrait_maps;portrait_attempt_at=0;request_portrait({10,10,88,88},1);
    frame();check(!captured(1) && portrait_maps==maps_before,"portrait copy never maps on the same Present");
    auto finish_candidate=[&](){for(int attempt=0;attempt<60 && portrait_staging;++attempt){c->Flush();Sleep(2);frame();}};
    finish_candidate();
    check(!captured(1) && portrait_confirmation.present && flag(&portrait_requested) && avatar_view,"first valid capture keeps fallback and portrait request");
    // User 2026-10-30: keep the first source valid but replace it with a different face.
    const auto face_scene=scene;
    for(unsigned y=10;y<98;++y)for(unsigned x=10;x<98;++x)scene[y*1920+x]^=0x00a07090u;
    portrait_confirmation.at=GetTickCount64()-500;portrait_attempt_at=0;frame();finish_candidate();
    check(!captured(1) && flag(&portrait_requested) && avatar_view,"different second valid source cannot freeze the first terrain capture");
    scene=face_scene;
    portrait_confirmation.at=GetTickCount64()-500;portrait_attempt_at=0;frame();finish_candidate();
    check(!captured(1) && flag(&portrait_requested),"changed third source replaces the pending sample");
    auto sample_at=portrait_confirmation.at;auto map_count=portrait_maps;portrait_attempt_at=0;frame();
    check(!portrait_staging && portrait_maps==map_count && portrait_confirmation.at==sample_at,"no second GPU capture or comparison before 500ms");
    portrait_confirmation.at=GetTickCount64()-500;portrait_attempt_at=0;frame();finish_candidate();
    check(available() && captured(1),"original source texture captured and overlay draw completed");
#ifndef NO_RUNTIME_LOG
    check(portrait_sample_logs>=4 && portrait_accept_logs==1,"minimal sample diagnostics mark only the confirmed capture accepted");
#endif
    auto *good_face=portrait_view;portrait_attempt_at=0;request_portrait({10,100,88,88},2);frame();
    check(!captured(2) && portrait_view==good_face,"bad replacement preserves the last validated portrait");
    check(!portrait_confirmation.present,"revision change clears pending CPU sample");finish_candidate();
    portrait_attempt_at=0;request_portrait({10,10,88,88},2);frame();finish_candidate();
    check(portrait_confirmation.present && !captured(2) && portrait_view==good_face,"new revision needs two samples while preserving previous face");
    request_portrait({13,10,88,88},2);check(!portrait_confirmation.present,"source rect change clears CPU sample");
    {
        // Claude 2026-10-28: 인터페이스 없는 셰이더의 클래스 인스턴스는 0이 정상.
        // Compare the actual GetShader counts/pointers before and after drawing.
        HMODULE compiler=LoadLibraryW(L"d3dcompiler_47.dll");check(compiler!=nullptr,"fixture shader compiler available");
        auto compile=reinterpret_cast<decltype(&D3DCompile)>(GetProcAddress(compiler,"D3DCompile"));check(compile!=nullptr,"fixture compiler export");
        const char *hlsl=R"hlsl(
            struct V {float4 pos:SV_POSITION;float2 uv:TEXCOORD0;};
            V seeded_vs(float4 pos:POSITION){V v;v.pos=pos;v.uv=float2(0,0);return v;}
            float4 seeded_ps(V v):SV_TARGET{return float4(v.uv,0,1);}
        )hlsl";
        ID3DBlob *vblob=nullptr,*pblob=nullptr,*errors=nullptr;
        HRESULT hr=compile(hlsl,strlen(hlsl),nullptr,nullptr,nullptr,"seeded_vs","vs_5_0",D3DCOMPILE_SKIP_OPTIMIZATION,0,&vblob,&errors);if(FAILED(hr) && errors)fprintf(stderr,"%s",static_cast<const char *>(errors->GetBufferPointer()));drop(errors);check(SUCCEEDED(hr),"fixture vertex shader compiles");
        hr=compile(hlsl,strlen(hlsl),nullptr,nullptr,nullptr,"seeded_ps","ps_5_0",D3DCOMPILE_SKIP_OPTIMIZATION,0,&pblob,&errors);if(FAILED(hr) && errors)fprintf(stderr,"%s",static_cast<const char *>(errors->GetBufferPointer()));drop(errors);check(SUCCEEDED(hr),"fixture pixel shader compiles");
        ID3D11VertexShader *seed_vs=nullptr;ID3D11PixelShader *seed_ps=nullptr;ID3D11InputLayout *seed_layout=nullptr;
        check(SUCCEEDED(d->CreateVertexShader(vblob->GetBufferPointer(),vblob->GetBufferSize(),nullptr,&seed_vs)) && SUCCEEDED(d->CreatePixelShader(pblob->GetBufferPointer(),pblob->GetBufferSize(),nullptr,&seed_ps)),"distinct VS/PS without dynamic interfaces");
        D3D11_INPUT_ELEMENT_DESC element{"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0};
        check(SUCCEEDED(d->CreateInputLayout(&element,1,vblob->GetBufferPointer(),vblob->GetBufferSize(),&seed_layout)),"nonnull fixture input layout");
        ID3D11Texture2D *depth_tex=nullptr,*extra_tex=nullptr;ID3D11DepthStencilView *depth_view=nullptr;ID3D11RenderTargetView *extra_target=nullptr;
        auto depth_desc=desc;depth_desc.Format=DXGI_FORMAT_D32_FLOAT;depth_desc.BindFlags=D3D11_BIND_DEPTH_STENCIL;
        check(SUCCEEDED(d->CreateTexture2D(&depth_desc,nullptr,&depth_tex)) && SUCCEEDED(d->CreateDepthStencilView(depth_tex,nullptr,&depth_view)) && SUCCEEDED(d->CreateTexture2D(&desc,nullptr,&extra_tex)) && SUCCEEDED(d->CreateRenderTargetView(extra_tex,nullptr,&extra_target)),"nonnull depth view and second render target");
        ID3D11Buffer *seed_buffer=nullptr;D3D11_BUFFER_DESC buffer_desc{};buffer_desc.ByteWidth=16;buffer_desc.Usage=D3D11_USAGE_DEFAULT;buffer_desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        check(SUCCEEDED(d->CreateBuffer(&buffer_desc,nullptr,&seed_buffer)),"distinct original constant buffer");
        ID3D11RenderTargetView *targets[2]{original_target,extra_target};c->OMSetRenderTargets(2,targets,depth_view);
        D3D11_VIEWPORT views[2]{original_viewport,{12,13,40,50,.2f,.8f}};c->RSSetViewports(2,views);
        D3D11_RECT rects[2]{{1,2,33,44},{10,20,300,400}};c->RSSetScissorRects(2,rects);
        FLOAT factors[4]{.1f,.2f,.3f,.4f};c->OMSetBlendState(blend,factors,0x76543210);c->OMSetDepthStencilState(depth,17);c->RSSetState(scissor_state);
        c->IASetInputLayout(seed_layout);c->VSSetShader(seed_vs,nullptr,0);c->PSSetShader(seed_ps,nullptr,0);c->VSSetConstantBuffers(0,1,&seed_buffer);c->PSSetConstantBuffers(0,1,&seed_buffer);c->PSSetShaderResources(0,1,&avatar_view);c->PSSetSamplers(0,1,&sampler);
        {PipelineState before_state(c);frame();PipelineState after_state(c);pipeline_equal(before_state,after_state);}
        drop(seed_buffer);drop(depth_view);drop(depth_tex);drop(extra_target);drop(extra_tex);drop(seed_layout);drop(seed_vs);drop(seed_ps);drop(vblob);drop(pblob);FreeLibrary(compiler);
    }
    c->OMSetRenderTargets(1,&original_target,nullptr);c->RSSetViewports(1,&original_viewport);
    D3D11_PRIMITIVE_TOPOLOGY topology;c->IAGetPrimitiveTopology(&topology);check(topology==D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP,"immediate primitive topology preserved");
    UINT count=1;D3D11_VIEWPORT viewport{};c->RSGetViewports(&count,&viewport);check(count==1 && viewport.Width==733 && viewport.TopLeftX==5,"immediate viewport preserved");
    ID3D11RenderTargetView *after=nullptr;c->OMGetRenderTargets(1,&after,nullptr);check(after==original_target,"immediate render target preserved");if(after)after->Release();
    D3D11_TEXTURE2D_DESC staging=desc;staging.BindFlags=0;staging.Usage=D3D11_USAGE_STAGING;staging.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D *readback=nullptr;check(SUCCEEDED(d->CreateTexture2D(&staging,nullptr,&readback)),"readback buffer created");c->CopyResource(readback,back);
    D3D11_MAPPED_SUBRESOURCE mapped{};check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"overlay pixels mapped");
    for(unsigned y=0;y<1080;++y)memcpy(pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,1920*4);c->Unmap(readback,0);
    const auto composited_pixels=pixels;
    c->UpdateSubresource(back,0,nullptr,scene.data(),1920*4,0);portrait_mask_frame(d,c,back);
    c->CopyResource(readback,back);check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"isolated circular portrait mapped");
    for(unsigned y=0;y<1080;++y)memcpy(pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,1920*4);c->Unmap(readback,0);
    check(pixels[956*1920+30]==0xff63877cu,"circular portrait corner preserves the underlying map");
    check((pixels[1000*1920+74]&0xffffffu)==0x34485fu,"isolated circular portrait retains the original RGB");
    pixels=composited_pixels;
    check((pixels[1000*1920+74]&0xffffffu)==0x34485fu,"portrait RGB stays visible even when captured source alpha is zero");
    check((pixels[520*1920+130]&0xffffffu)==0x516f66u,"사용자 결정 2026-10-28 드래그 헤드: outside the bubble shadow has exactly the 18 percent focus dim");
    {const unsigned ink=pixels[800*1920+152];check(((ink>>16)&255)<0x40 && ((ink>>8)&255)<0x40 && (ink&255)<0x40,"ink background is dark instead of washed-out gray");}
    {   // the panel frame (local228's original list window cell is no longer handed over; local356 draws its own)
        const Rect p=panel_rect(head.x);const int px0=static_cast<int>(p.x),py0=static_cast<int>(p.y),ph=static_cast<int>(p.h);
        const auto at=[&](int x,int y){return pixels[static_cast<size_t>(py0+y)*1920+px0+x];};
        // local356: our own gold frame - a 2 px line at 3 on all four sides, a 1 px line at 9, an L bracket in each corner and a knot at
        // the top centre that interrupts the lines (red channel: gold > 150, the ink-brown fill < 0x50).
        const auto red=[&](int x,int y){return (at(x,y)>>16)&255u;};const int kx=static_cast<int>(p.w)/2;
        const auto own_frame=[&](const char *what){
            check(red(60,3)>150 && red(60,4)>150 && red(3,60)>150 && red(4,60)>150 && red(static_cast<int>(p.w)-4,60)>150 && red(60,ph-4)>150,what);
            check(red(60,9)>140 && red(9,60)>140 && red(60,6)<0x50 && red(6,60)<0x50,"local356 frame: the inner 1 px line at 9, the fill between the lines");
            check(red(14,30)>150 && red(30,14)>150 && red(static_cast<int>(p.w)-14,30)>150 && red(14,ph-30)>150,"local356 frame: an L bracket in each corner");
            check(red(kx-25,8)>150 && red(kx-22,9)<0x50 && red(kx,8)>150,"local356 frame: the top knot's squares and bridge, the inner line stopped under it");
        };
        own_frame("local356: the overlay's own gold double line on all four sides");
        const unsigned fill=at(200,ph-40);check(((fill>>16)&255)<0x40 && ((fill>>8)&255)<0x40,"the frame's fill stays the dark panel");
    }
    bitmap("advisor_briefing_preview.bmp",pixels,1920,1080);
    // The panel is look::kPanelOpacity translucent: a glyph pixel is the name colour at that opacity plus at most the rest of the scene (<= 18 per channel).
    unsigned colored_pixels=0;
    for(int y=310;y<470;++y)for(int x=210;x<360;++x)for(unsigned ink:look::kNames){
        bool near_ink=true;for(int shift=0;shift<24;shift+=8){int want=static_cast<int>(((ink>>shift)&255)*look::kPanelOpacity),got=static_cast<int>((pixels[y*1920+x]>>shift)&255);if(got<want-4 || got>want+22)near_ink=false;}
        if(near_ink)++colored_pixels;
    }
    check(colored_pixels>20,"rendered officer names use the repeating high-contrast palette rather than plain body ink");
    HDC dc=CreateCompatibleDC(nullptr);HFONT font=serif_font(dc,23);auto old=SelectObject(dc,font);wchar_t face[LF_FACESIZE]{};GetTextFaceW(dc,LF_FACESIZE,face);
    check(_wcsicmp(face,L"Noto Serif KR")==0 || _wcsicmp(face,L"함초롬바탕")==0 || _wcsicmp(face,L"바탕")==0 || _wcsicmp(face,L"Batang")==0,"bubble uses an available Korean serif family instead of the old system sans font");SelectObject(dc,old);DeleteObject(font);DeleteDC(dc);
    unsigned expected=pixels[800*1920+152];
    ID3D11Texture2D *srgb_back=nullptr,*srgb_readback=nullptr;auto srgb_desc=desc;srgb_desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    check(SUCCEEDED(d->CreateTexture2D(&srgb_desc,nullptr,&srgb_back)),"sRGB game-style target created");
    c->UpdateSubresource(srgb_back,0,nullptr,scene.data(),1920*4,0);portrait_attempt_at=0;request_portrait({10,10,88,88},3);
    portrait_confirmation.present=true;draw(d,c,srgb_back,srgb_desc);
    check(!portrait_confirmation.present,"format reset clears the CPU confirmation sample");
    auto srgb_staging=staging;srgb_staging.Format=srgb_desc.Format;check(SUCCEEDED(d->CreateTexture2D(&srgb_staging,nullptr,&srgb_readback)),"sRGB readback created");c->CopyResource(srgb_readback,srgb_back);
    check(SUCCEEDED(c->Map(srgb_readback,0,D3D11_MAP_READ,0,&mapped)),"sRGB output mapped");unsigned actual=*reinterpret_cast<const unsigned *>(static_cast<const unsigned char *>(mapped.pData)+800*mapped.RowPitch+152*4);c->Unmap(srgb_readback,0);
    for(unsigned channel=0;channel<3;++channel)check(std::abs(static_cast<int>((actual>>(channel*8))&255)-static_cast<int>((expected>>(channel*8))&255))<=12,"sRGB output retains intended ink colors rather than lifting them to gray (blending the translucent panel in linear space differs by a few levels, a gray lift by far more)");
    srgb_readback->Release();srgb_back->Release();
    check(widget(74,1000,false)==1 && widget(30,956,false)==0,"only the circular face consumes portrait clicks");
    check(bubble.w==1160 && bubble.h==1000,"user 2026-10-27: window width and height double independently");
    check(widget(1252,79,true)==2 && widget(1000,79,true)==3 && widget(1168,79,true)==4,"user 2026-10-27: top-right arrows and close hit boxes match the header controls");
    check(widget(208,985,true)==9 && widget(260,985,true)==9,"old footer arrow positions no longer dispatch navigation");
    check(widget(1078,985,true)==5 && widget(1194,985,true)==6 && widget(400,800,true)==9 && widget(1078,230,true)==7 && widget(1198,230,true)==14,"deletion, real-estate and body input stay within the redesigned bubble");
    toast(L"지금부터 낙양의 토목공사를 시작합니다.");
    check(!messages.empty() && raster_toast(c,L"지금부터 낙양의 토목공사를 시작합니다.") && toast_view,"the military message rasterizes through the real device");
    messages.clear();
    {   // 2026-12-18 user: one message at a time, letter by letter; a click shows the rest, the next click goes on, the last one closes
        using advisor_messages::Queue;using namespace advisor_messages;
        Queue q;unsigned long long t=1000;auto run=[&](unsigned long long ms){for(;ms;){const auto step=(std::min)(ms,16ull);t+=step;ms-=step;q.advance(t,false);}};
        q.push(L"첫 번째 소식입니다",0,0,t);q.push(L"두 번째",0,0,t);q.push(L"두 번째",0,0,t);
        check(q.items.size()==2 && q.typing.shown()==1,"two messages wait in line; the same words are not repeated");
        run(kLetterMs*4);check(q.typing.shown()==5 && !q.typing.done(),"a letter at a time");
        run(kLetterMs*10);check(q.typing.done() && q.typing.shown()==10,"the whole message");
        run(5500-kLetterMs*4);check(q.text()==L"첫 번째 소식입니다","5 s later it still stands although another waits");
        while(q.text()!=L"두 번째" && t<9000)run(16);check(q.text()==L"두 번째" && q.items.size()==1,"after 6 s the next one comes");
        q.click(t);check(q.typing.shown()==4 && q.items.size()==1,"a click shows all of it");q.click(t);check(q.empty(),"the next click closes the last one");
        q.push(L"긴 안내",15000,0,t);run(4*kLetterMs+14000);check(!q.empty(),"a message may ask for a longer time");q.push(L"다음",0,0,t);run(16);check(q.text()==L"다음","once its 6 s are over it gives way to a new one");
        q.clear();q.push(L"켬",0,1,t);q.push(L"다른 소식",0,0,t);q.push(L"끔",0,1,t);check(q.items.size()==2 && q.text()==L"끔","a button's new message takes the old one's place");
        q.clear();for(int i=0;i<40;++i)q.push(std::to_wstring(i),0,0,t);check(q.items.size()==kWaiting+1 && q.text()==L"0" && q.items.back().text==L"39","the line has an end: the oldest waiting ones go");
        q.clear();q.push(L"보고 창이 열린 동안",0,0,t);for(int i=0;i<900;++i){t+=16;q.advance(t,true);}check(q.typing.shown()==1,"it waits while the report is open");
        t+=60000;q.advance(t,false);check(!q.empty() && !q.typing.done(),"a long stop without frames does not use the message up");
        // through the real input and the real device: the message holds the proposal back, both at the same place
        Model before=model;Model idle;idle.offers=1;idle.generation=before.generation+1;idle.adviser=before.adviser;publish(idle,true);closing=false;
        messages.clear();const std::wstring words=L"파괴공작 준비를 마쳤습니다. 어느 지역에서든 계략 [건물파괴]를 쓰면 실패할 계략도 성공합니다.";
        HWND hwnd=CreateWindowExW(0,L"STATIC",L"message input fixture",WS_POPUP,0,0,1920,1080,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        const int saved_w=unified_overlay::buffer_width,saved_h=unified_overlay::buffer_height;unified_overlay::buffer_width=1920;unified_overlay::buffer_height=1080;
        auto shoot=[&](const wchar_t *name){c->UpdateSubresource(back,0,nullptr,scene.data(),1920*4,0);draw(d,c,back,desc);if(!name)return;
            D3D11_MAPPED_SUBRESOURCE map{};std::vector<unsigned> shot(1920*1080);c->CopyResource(readback,back);check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&map)),"message picture");
            for(unsigned y=0;y<1080;++y)memcpy(shot.data()+y*1920,static_cast<unsigned char *>(map.pData)+y*map.RowPitch,1920*4);c->Unmap(readback,0);png(name,shot,1920,1080);};
        shoot(nullptr);shoot(nullptr);check(offer_typing_kind==0 && !offer_typing.done(),"the proposal's words come letter by letter too");shoot(L"advisor_message_offer.png");
        const Rect ob=offer_box(head.x,head.y),yes=offer_button(ob,true);check(widget(yes.x+9,yes.y+9,false)==10,"its buttons work from the start");
        toast(words);toast(L"둘째 소식");shoot(nullptr);const void *made=toast_view;
        check(toast_lines.size()==3 && letters(toast_lines)+2==words.size(),"a long message wraps instead of being cut");
        const Rect box=message_box(head.x,head.y,message_h);check(box.y+box.h<=head.y-44 && box.y>=16 && widget(yes.x+9,yes.y+9,false)!=10,"the proposal waits behind the message");
        messages.typing.age=kLetterMs*20;shoot(L"advisor_message_half.png");check(made==toast_view && messages.typing.shown()>=20 && messages.typing.shown()<words.size(),"typing draws no text again");
        auto press=[&](UINT kind){return input(hwnd,kind,0,MAKELPARAM(static_cast<int>(box.x+60),static_cast<int>(box.y+30)));};
        check(press(WM_LBUTTONDOWN) && press(WM_LBUTTONUP) && messages.typing.done() && messages.text()==words,"a click on the box shows the whole message and does not reach the map");shoot(L"advisor_message_full.png");
        press(WM_LBUTTONDOWN);press(WM_LBUTTONUP);check(messages.text()==L"둘째 소식" && !messages.typing.done(),"the next click brings the next message");
        press(WM_LBUTTONDOWN);messages.next(GetTickCount64());press(WM_LBUTTONUP);check(messages.empty(),"a click begun on a message that has gone does nothing");
        unsigned none=0;check(!take(none),"the clicks never reach the report's actions");
        shoot(nullptr);check(widget(yes.x+9,yes.y+9,false)==10,"then the proposal is back");
        publish({},false);toast(L"다른 화면");check(is_visible() && flag(&toast_only),"a message shows on other screens");messages.clear();shoot(nullptr);check(!is_visible(),"and the overlay goes with the last one");
        DestroyWindow(hwnd);unified_overlay::buffer_width=saved_w;unified_overlay::buffer_height=saved_h;before.generation+=2;publish(before,true);opened_at=GetTickCount64()-300;
    }
    {   // 2026-11-08 user: the seventh button opens the owned-castle list; rows are direct hit targets.
        m.city_list=true;m.cities={L"낙양",L"허창",L"업"};++m.generation;publish(m,true);opened_at=GetTickCount64()-300;
        Rect panel=panel_rect(head.x);
        for(unsigned i=0;i<3;++i){Rect cell=city_cell(panel,i,3);check(widget(cell.x+4,cell.y+4,true)==100+static_cast<int>(i),"city row hit box matches the three-column grid");}
        check(widget(control(3,panel).x+2,control(3,panel).y+2,true)==9 && widget(control(5,panel).x+2,control(5,panel).y+2,true)==9,"report paging/deletion buttons are not hit targets in the city list");
        check(widget(control(7,panel).x+2,control(7,panel).y+2,true)==7,"the real-estate button stays available as the way back");
        m.city_list=false;m.cities.clear();++m.generation;publish(m,true);
    }
    dc=CreateCompatibleDC(nullptr);HFONT body=cached_font(dc,0);LOGFONTW actual_font{};GetObjectW(body,sizeof(actual_font),&actual_font);
    check(actual_font.lfHeight==-23 && actual_font.lfWeight>=FW_SEMIBOLD && cached_font(dc,0)==body,"user 2026-10-27: stronger body strokes retain font size and cached response speed");
    SelectObject(dc,body);int extent=0;auto lines=body_lines(dc,L"• 가나다라마바 사아자차카타 파하가나다라 마바사아자차\n\n다음 보고",125,extent);
    check(lines.size()>3 && lines[0].bullet && lines[0].x==80 && !lines[1].bullet && lines[1].x==80,"wrapped report bullets keep their hanging indentation");
    check(lines.back().x==56 && extent>static_cast<int>(lines.size())*36,"paragraph spacing separates distinct reports without changing glyph size");
    lines=body_lines(dc,L"• 유비  ·  200\n• 제갈량  ·  1200",1048,extent);
    check(lines.size()==4 && lines[1].right==440 && lines[3].right==440 && lines[1].y==lines[0].y,"officer names and money totals form measured columns with right-aligned amounts");
    std::wstring income=income_summary(L"제1군단",{{10,L"56105"},{11,L"(+0)"},{12,L"0"},{13,L"0"},{19,L"209376"},{20,L"(-3665)"},{21,L"0"},{22,L"3665"},{28,L"110000"},{29,L"(+0)"},{30,L"0"},{31,L"—"},{37,L"0"},{38,L"(+0)"},{39,L"0"},{40,L"—"}});
    lines=body_lines(dc,L"• 10일차 · "+income,1048,extent);
    check(lines.size()==26 && lines[7].right==lines[12].right && lines[12].right==lines[17].right && lines[17].right==lines[22].right,"gold, grain, soldiers and military-point stock values share one fixed right edge");
    check(lines[6].y==lines[10].y && lines[1].header && !lines[6].header && lines[7].text==L"56,105","table headers and all five cells stay on their own shared row baseline");
    check(lines[2].right==lines[7].right && lines[2].header && lines[7].right>lines[7].x,"numeric columns right-align their header with their values");
    {   // ---- user 2026-11-07: tab-separated runs are aligned tables; messages without a row stay text ----
        auto width_of=[&](const std::wstring &t){SIZE e{};GetTextExtentPoint32W(dc,t.c_str(),static_cast<int>(t.size()),&e);return static_cast<int>(e.cx);};
        std::vector<TableBand> bands;
        const std::wstring table=table_block({discovery_scene_row(0,L"관우",L"청룡언월도",L"",true),discovery_scene_row(2,L"장비",L"호로병",L"낙양",true),discovery_scene_row(0,L"조운",L"용담창",L"",true)});
        lines=body_lines(dc,L"• 앞 소식\n\n"+table+L"\n\n• 뒤 소식",1048,extent,&bands);
        check(bands.size()==4 && bands[0].header && !bands[1].header && bands[0].index==0 && bands[3].index==3 && bands[0].y<bands[1].y && bands[2].y<bands[3].y,"one band per table row, the first one is the header");
        check(lines.size()==18 && lines.front().text==L"앞 소식" && lines.back().text==L"뒤 소식" && !lines.front().table && !lines.back().table && lines[1].table && lines[16].table,"text before and after a table stay ordinary text lines (fallback for unparsed messages)");
        bool aligned=true,inside=true;
        for(int row=1;row<4;++row)for(int col=0;col<4;++col){
            const auto &head_cell=lines[1+col],&cell=lines[1+row*4+col];
            aligned=aligned && cell.x==head_cell.x && cell.y==lines[1+row*4].y && !cell.header && cell.table;
            inside=inside && cell.y>=bands[row].y && cell.y<bands[row].y+bands[row].h;
        }
        check(aligned && inside && lines[1].header && lines[1].x<lines[2].x && lines[2].x<lines[3].x && lines[3].x<lines[4].x,"cells of one column share x, columns run left to right, each row's text lies inside its band");
        std::vector<std::wstring> columns[4];for(int row=0;row<4;++row)for(int col=0;col<4;++col)columns[col].push_back(lines[1+row*4+col].text);
        bool measured=true;for(int col=0;col<3;++col){int widest=0;for(const auto &t:columns[col])widest=(std::max)(widest,width_of(t));measured=measured && lines[2+col].x-lines[1+col].x>=widest+look::kCellGap;}
        check(measured && bands[1].h==look::kLinePitch+look::kRowPad,"column widths come from the measured content plus the gap; single-line rows have the base height");
        // a narrow window wraps long cells, keeps every character and every line inside the window
        const std::wstring wide=table_block({discovery_scene_row(1,L"가후",L"조루",L"진창",true),discovery_scene_row(1,L"조조",L"유도",L"",false)});
        std::vector<TableBand> narrow_bands;auto narrow=body_lines(dc,wide,360,extent,&narrow_bands);
        size_t want=0,got=0;for(wchar_t ch:wide)if(ch!=L'\t' && ch!=L'\n' && ch!=L' ')++want;
        bool fits=true;for(const auto &l:narrow){for(wchar_t ch:l.text)if(ch!=L' ')++got;fits=fits && (l.right?l.right:l.x+width_of(l.text))<=56+360-look::kTablePad+1;}
        check(want==got && fits && narrow.size()>12 && narrow_bands.size()==3 && narrow_bands[1].h>look::kLinePitch+look::kRowPad,"in a narrow window long cells wrap inside their column, no text is lost or clipped");
        // paging: a different card is a different body; tables are rebuilt without stale bands
        std::vector<TableBand> second;lines=body_lines(dc,L"• 한 줄",1048,extent,&second);
        check(second.empty() && lines.size()==1,"a body without a table has no bands");
        lines=body_lines(dc,L"항목\t값\n가\t1,200\n나\t-30\n\n• 끝",1048,extent,&second);
        check(second.size()==3 && lines.size()==7 && lines[3].right>0 && lines[5].right==lines[3].right && lines[6].text==L"끝","a numeric second column is right-aligned from the header down");
        // local130: advice cards (\x1E + title) each get one boxed band; the title is a gold header line; the boxes do not overlap
        std::vector<TableBand> cards;lines=body_lines(dc,L"\x1E매복기동  ·  준비 2개\n본문 한 줄\n\x1E건물파괴  ·  준비 1개\n본문",1048,extent,&cards);
        check(cards.size()==2 && cards[0].index==kCardBand && cards[1].index==kCardBand && cards[0].y+cards[0].h<cards[1].y && cards[1].y+cards[1].h<=extent &&
              lines.size()==4 && lines[0].header && lines[0].text==L"매복기동  ·  준비 2개" && !lines[1].header && lines[1].y>cards[0].y && lines[1].y+32<=cards[0].y+cards[0].h,
              "each advice card is one box around its title and text");
    }
    DeleteDC(dc);
    check(input(nullptr,WM_KEYUP,VK_ESCAPE,0) && flag(&pending)==2,"Escape closes the bubble without passing through to game");
    unsigned generation=0;check(take(generation)==2 && generation==m.generation && input_dispatches==1,"diagnostic input delay measures queue dispatch without changing game memory");
    HWND fixture_window=CreateWindowExW(0,L"STATIC",L"inbox input fixture",WS_POPUP,0,0,1280,720,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    check(fixture_window!=nullptr,"hidden fixture-owned client window, never the game");
    unified_overlay::buffer_width=1280;unified_overlay::buffer_height=720;
    LPARAM face_point=MAKELPARAM(49,667);
    check(input(fixture_window,WM_LBUTTONDOWN,0,face_point) && armed==1,"real client geometry maps a 1280x720 face press to the virtual portrait");
    check(input(fixture_window,WM_LBUTTONUP,0,face_point) && take(generation)==1 && generation==m.generation,"matching press/release publishes one portrait click");
    {   // 2026-11-08 user live report: city names looked like plain text. The real input path must post the row action.
        m.city_list=true;m.cities={L"낙양",L"허창",L"업"};++m.generation;publish(m,true);
        Rect panel=panel_rect(head.x),cell=city_cell(panel,1,3);
        const int cx=static_cast<int>((cell.x+4)*1280/1920),cy=static_cast<int>((cell.y+4)*720/1080);
        LPARAM city_point=MAKELPARAM(cx,cy);
        check(input(fixture_window,WM_LBUTTONDOWN,0,city_point) && armed==101,"real client click arms the second city row");
        check(input(fixture_window,WM_LBUTTONUP,0,city_point) && take(generation)==101 && generation==m.generation,"city row click posts its index action through the real input path");
        m.city_list=false;m.cities.clear();++m.generation;publish(m,true);
    }
    input(fixture_window,WM_LBUTTONDOWN,0,face_point);++m.generation;publish(m,true);input(fixture_window,WM_LBUTTONUP,0,face_point);
    check(take(generation)==0 && input_cancel_generation==1,"generation cancellation is counted separately from queue and drawing latency");
    input(fixture_window,WM_LBUTTONDOWN,0,face_point);input(fixture_window,WM_CAPTURECHANGED,0,0);input(fixture_window,WM_LBUTTONUP,0,face_point);
    check(take(generation)==0,"capture loss still cancels input instead of replaying a click");DestroyWindow(fixture_window);
    m.collecting=true;++m.generation;publish(m,true);check(!input(nullptr,WM_KEYUP,VK_ESCAPE,0),"progress mode does not open the inbox");
    m.collecting=false;m.open=false;++m.generation;publish(m,true);closed_at=GetTickCount64()-200;frame(); // 사용자 결정 2026-10-28 드래그 헤드: finish the 140ms close before isolating the native mask.
    mask_report(true);std::vector<unsigned> flash(1920*1080,0xffeeeeeeu);c->UpdateSubresource(back,0,nullptr,flash.data(),1920*4,0);draw(d,c,back,desc);
    auto sample=[&](){c->CopyResource(readback,back);check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"transition frame maps for verification");unsigned value=*reinterpret_cast<const unsigned *>(static_cast<const unsigned char *>(mapped.pData)+300*mapped.RowPitch+900*4);c->Unmap(readback,0);return value;};
    check(sample()==scene[300*1920+900],"a native report-colored frame is replaced by the preceding clean scene before presentation");
    publish(m,false);check(needs_draw() && !is_visible(),"report masking still renders when the normal inbox HUD is hidden");c->UpdateSubresource(back,0,nullptr,flash.data(),1920*4,0);draw(d,c,back,desc);check(sample()==scene[300*1920+900],"hidden native report state cannot bypass the presentation mask");publish(m,true);
    mask_report(false);
    for(unsigned i=0;i<2;++i){c->UpdateSubresource(back,0,nullptr,flash.data(),1920*4,0);draw(d,c,back,desc);check(sample()==scene[300*1920+900],"native report cleanup is masked for two final presentation frames");}
    c->UpdateSubresource(back,0,nullptr,flash.data(),1920*4,0);draw(d,c,back,desc);check(sample()==0xffeeeeeeu,"normal scene updates resume after the short report cleanup tail");
    m.collecting=true;publish(m,false);progress_flags(false,false);auto held_copies=scene_copies;
    c->UpdateSubresource(back,0,nullptr,flash.data(),1920*4,0);draw(d,c,back,desc);
    check(scene_copies==held_copies && !is_visible() && needs_draw(),"hidden interaction keeps report-window entry alive but does not capture diplomacy");
    progress_flags(true,true);frame();check(is_visible() && scene_copies==held_copies+1,"clean progress resumes without new event/model publication");
    mask_report(true);c->UpdateSubresource(back,0,nullptr,flash.data(),1920*4,0);draw(d,c,back,desc);
    check(sample()==scene[300*1920+900],"report mask uses the refreshed map rather than stale diplomacy");mask_report(false);frame();frame();
    m.collecting=false;publish(m,true);
    // local307: a running duel (the flag the briefing hooks publish) hides everything, drops the input blocks, and gives it back as it was
    check(needs_draw() && is_visible(),"briefing drawn before a duel");
    InterlockedExchange(&wheel_block,1);InterlockedExchange(&block_buttons,1);
    check(set_duel(true) && !set_duel(true),"the duel flag reports only its change");
    check(!needs_draw() && is_visible() && !flag(&wheel_block) && !flag(&block_buttons),"a running duel stops drawing and the input blocks without touching the briefing's own visibility");
    mask_report(true);check(!needs_draw(),"the report mask does not draw during a duel either");mask_report(false);
    check(!input(nullptr,WM_MOUSEWHEEL,0,0) && !flag(&wheel_block),"no input is taken during a duel");
    check(set_duel(false) && needs_draw() && is_visible(),"the briefing is back after the duel");
    m.open=true;m.title=L"수입과 지출 · 4건";m.body=L"• 10일차 · "+income+L"\n\n• 10일차 · "+income_summary(L"제2군단",{{10,L"22667"},{11,L"(-3005)"},{12,L"0"},{13,L"3005"},{19,L"128268"},{20,L"(-2406)"},{21,L"0"},{22,L"2406"},{28,L"41626"},{29,L"(+0)"},{30,L"0"},{31,L"—"},{37,L"0"},{38,L"(+0)"},{39,L"0"},{40,L"—"}});++m.generation;post_input(4,m.generation);check(take(generation)==4,"navigation latency probe consumes its own posted ticket");publish(m,true,true);opened_at=GetTickCount64()-300;frame();c->CopyResource(readback,back);
    check(input_accepted==1 && render_input_started==0 && input_posts>=3,"accepted input is timed through updated GPU command submission without changing its dispatch");
    check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"aligned income preview mapped");for(unsigned y=0;y<1080;++y)memcpy(pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,1920*4);c->Unmap(readback,0);bitmap("advisor_income_preview.bmp",pixels,1920,1080);
    {   // visual preview of the report tables (user 2026-11-07): a 22-message "전해 온 소식" page shaped like the in-game screenshot, merged into one table per kind
        Card page;page.kind=Kind::News;
        auto msg=[&](unsigned day,const wchar_t *text){Event e;e.day=day;e.text=text;page.events.push_back(e);};
        msg(10,L"정욱, 양양의 탐색에 실패");msg(10,L"최림, 격려의 서 발견");msg(8,L"전령\n보고드립니다.\n김선군의 사자가\n조조님께 알현을 요청하였습니다.");
        {Event e;e.day=8;e.text=e.report=L"한기가 여궁에서 명승을 발견했습니다.";e.row=discovery_scene_row(0,L"한기",L"여궁",L"",true);page.events.push_back(e);}
        msg(10,L"조휴부대, 병사감소에 의해 퇴각");msg(7,L"천시가 변했습니다.");msg(10,L"채염, 교란의 서 발견");msg(9,L"전령\n보고드립니다.\n유도군의 사자가\n조조님께 알현을 요청하였습니다.");
        msg(10,L"조조군, 유도군의 교환요청 거부");msg(6,L"서서, 풍운의 서 발견");msg(9,L"한현군, 유비군에 항복");msg(5,L"조조군, 유표군의 공격요청 승낙");
        msg(4,L"장합부대, 비어에 의해 출진불가");msg(4,L"황개, 시상의 탐색에 실패");msg(3,L"홍수가 발생했습니다.");msg(3,L"조운, 청룡의 서 발견");
        msg(2,L"조조군, 손권군측과 동맹 실패");msg(9,L"곽가, 모략의 서 발견");msg(2,L"전령\n유도군의 사자가 찾아왔습니다.");msg(1,L"가후가 새 임무를 받았습니다.");msg(10,L"조조, 유도의 등용에 성공");msg(6,L"최림, 완의 탐색을 단념");
        Model tm=m;tm.title=L"전해 온 소식 · 22건";tm.names={L"정욱",L"최림",L"한기",L"채염",L"서서",L"조운",L"황개",L"곽가",L"조조",L"전령"};
        tm.body=card_body(page);
        ++tm.generation;publish(tm,true,false);opened_at=GetTickCount64()-300;frame();c->CopyResource(readback,back);
        check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"report tables preview mapped");for(unsigned y=0;y<1080;++y)memcpy(pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,1920*4);c->Unmap(readback,0);bitmap("advisor_tables_preview.bmp",pixels,1920,1080);
        scrolling.shown=scrolling.target=720;frame();c->CopyResource(readback,back);   // second half of the same page
        check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"scrolled report tables preview mapped");for(unsigned y=0;y<1080;++y)memcpy(pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,1920*4);c->Unmap(readback,0);bitmap("advisor_tables_scrolled_preview.bmp",pixels,1920,1080);scrolling.reset();
        publish(m,true,false);opened_at=GetTickCount64()-300;frame();
    }
    {   // local222 report view preview (user 2026-11-17 reference screen): the same 22 messages as rows with name squares, chips and the detail panel
        std::vector<Event> all;
        auto add=[&](Kind kind,unsigned day,const wchar_t *text){Event e;e.kind=kind;e.day=day;e.text=text;all.push_back(e);};
        add(Kind::News,10,L"정욱, 양양의 탐색에 실패");add(Kind::Treasure,10,L"최림, 격려의 서 발견");add(Kind::Diplomacy,8,L"전령\n보고드립니다.\n김선군의 사자가\n조조님께 알현을 요청하였습니다.");
        {Event e;e.kind=Kind::Treasure;e.day=8;e.text=e.report=L"한기가 여궁에서 명승을 발견했습니다.";e.row=discovery_scene_row(0,L"한기",L"여궁",L"",true);all.push_back(e);}
        add(Kind::News,10,L"조휴부대, 병사감소에 의해 퇴각");add(Kind::Weather,7,L"천시가 변했습니다.");add(Kind::Treasure,10,L"채염, 교란의 서 발견");add(Kind::Diplomacy,9,L"전령\n보고드립니다.\n유도군의 사자가\n조조님께 알현을 요청하였습니다.");
        add(Kind::Diplomacy,10,L"조조군, 유도군의 교환요청 거부");add(Kind::Treasure,6,L"서서, 풍운의 서 발견");add(Kind::News,9,L"한현군, 유비군에 항복");add(Kind::Diplomacy,5,L"조조군, 유표군의 공격요청 승낙");
        add(Kind::News,4,L"장합부대, 비어에 의해 출진불가");add(Kind::News,4,L"황개, 시상의 탐색에 실패");add(Kind::Disaster,3,L"홍수가 발생했습니다.");add(Kind::Treasure,3,L"조운, 청룡의 서 발견");
        add(Kind::Diplomacy,2,L"조조군, 손권군측과 동맹 실패");add(Kind::Treasure,9,L"곽가, 모략의 서 발견");add(Kind::Diplomacy,2,L"전령\n유도군의 사자가 찾아왔습니다.");add(Kind::News,1,L"가후가 새 임무를 받았습니다.");add(Kind::Recruitment,10,L"조조, 유도의 등용에 성공");add(Kind::News,6,L"최림, 완의 탐색을 단념");
        std::stable_sort(all.begin(),all.end(),[](const Event &a,const Event &b){return a.day<b.day;});
        Model rm=m;rm.report=true;rm.open=true;rm.title=L"전체 소식 · 22건";rm.names.clear();
        {   // local229: the tabs as the hud makes them, one per topic in the list order: these 22 messages have ten (한기's row is a 명품 row) -> two lines
            Inbox ib;ib.begin(1,1);ib.append(all);
            for(const auto &card:ib.tabs())rm.tabs.push_back(std::wstring(report_tab_caption(card.tab))+L" "+std::to_wstring(card.events.size()));
        }
        rm.tabs.push_back(L"전체 22");rm.page=static_cast<unsigned>(rm.tabs.size()-1);rm.pages=static_cast<unsigned>(rm.tabs.size());
        const unsigned tab_n=static_cast<unsigned>(rm.tabs.size());
        check(tab_n==11 && rm.tabs[0]==L"명품 6" && rm.tabs[9]==L"사자 3" && tab_lines(tab_n)==2,"local229 preview: ten topic tabs and 전체 take two lines");
        for(size_t i=0;i<all.size();++i){ReportRow r=report_row(all[i],starts_with(all[i].text,L"전령\n")?std::wstring(L"전령"):std::wstring());r.unread=all[i].day>=9;rm.rows.push_back(r);}
        for(size_t i=0;i<rm.rows.size();++i)if(rm.rows[i].name==L"전령" && rm.rows[i].day==L"2일차")rm.selected=static_cast<unsigned>(i);
        const ReportRow &chosen=rm.rows[rm.selected];
        rm.facts=report_info(rm.rows,rm.rows.size(),1,10,0);rm.detail_title=report_detail_title(chosen);rm.detail_caption=report_detail_caption(chosen);rm.detail_body=chosen.detail;rm.records=report_records(rm.rows,chosen);rm.kinds=report_kinds(rm.rows);
        check(rm.kinds && rm.detail_title==L"전령" && rm.detail_caption==chosen.topic+L", 2일차","local228 preview: 전체 shows 구분; the detail heading is the name and \"topic, day\"");
        check(chosen.name==L"전령" && chosen.person==0 && rm.records.size()==2 && starts_with(rm.records[0],L"9일차\t") && starts_with(rm.records[1],L"8일차\t"),"preview: the chosen row's other messages under the same name are its records, newest first");
        skin_report=rm;
        ++rm.generation;publish(rm,true,false);opened_at=GetTickCount64()-300;hover=armed=0;frame();
        check(row_view_first()==0,"the UI thread sees which rows are on screen");
        D3D11_TEXTURE2D_DESC rows_desc{};body_texture->GetDesc(&rows_desc);
        check(rows_desc.Width==static_cast<UINT>(rows_rect(panel_rect(head.x),tab_n).w) && max_scroll==22*kRowPitch-(kRowsHeight-kTabHeight-kTabGap),"rows view: the body texture is the rows panel width and scrolls over every row (two tab lines: six rows shown)");
        c->CopyResource(readback,back);
        check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"report view preview mapped");for(unsigned y=0;y<1080;++y)memcpy(pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,1920*4);c->Unmap(readback,0);bitmap("advisor_report_preview.bmp",pixels,1920,1080);
        const Rect rp=panel_rect(head.x);const unsigned tabs=tab_n;
        for(unsigned i=0;i<tabs;++i){const Rect t=tab_rect(rp,i,tabs);check(widget(t.x+t.w/2,t.y+t.h/2,true)==40+static_cast<int>(i),"each tab is its own hit target (both lines)");}
        {   // local229 geometry: six tabs a line, the second line under the first; the info bar, its buttons, the header and the rows one line lower
            const Rect a=tab_rect(rp,0,tabs),b=tab_rect(rp,6,tabs),last=tab_rect(rp,tabs-1,tabs);
            check(b.x==a.x && b.y==a.y+kTabHeight+kTabGap && last.y==b.y && a.w==b.w && tab_rect(rp,5,tabs).y==a.y,"two lines: 6 + 5, the same width, the second line one tab line lower");
            check(info_rect(rp,tabs).y==info_rect(rp).y+kTabHeight+kTabGap && column_rect(rp,tabs).y==column_rect(rp).y+kTabHeight+kTabGap && rows_rect(rp,tabs).y+rows_rect(rp,tabs).h==rows_rect(rp).y+rows_rect(rp).h,"the info bar and header move down, the rows end where they did (the detail panel stays)");
            for(unsigned id:{7u,8u,13u,14u}){const Rect bt=control(id,rp,tab_shift(tabs));check(bt.y==control(id,rp).y+kTabHeight+kTabGap && widget(bt.x+bt.w/2,bt.y+bt.h/2,true)==static_cast<int>(id),"the info bar's buttons move with it and stay clickable");}
            for(unsigned n=1;n<=kTabsPerLine;++n){const Rect t=tab_rect(rp,n-1,n);const float width=(std::min)(static_cast<float>(kTabMaxWidth),(rp.w-48-kTabGap*static_cast<float>(n-1))/n);
                check(tab_shift(n)==0 && t.y==rp.y+kTabTop && t.w==width && t.x==rp.x+24+static_cast<float>(n-1)*(width+kTabGap),"nine tabs or fewer: one line exactly as before");}
            check(tab_lines(kReportTabs)==2 && tab_rect(rp,kReportTabs-1,kReportTabs).x+tab_rect(rp,kReportTabs-1,kReportTabs).w<=rp.x+rp.w-24+0.5f,"eighteen tabs fit two lines");
        }
        for(unsigned i=0;i<6;++i){const Rect r=row_rect(rp,i,0,tabs);check(widget(r.x+r.w/2,r.y+r.h/2,true)==1000+static_cast<int>(i),"each visible row is its own hit target");}
        const Rect detail=detail_rect(rp);check(widget(detail.x+40,detail.y+40,true)==9,"the detail panel is body, not a row");
        const Rect five=control(5,rp);check(widget(five.x+five.w/2,five.y+five.h/2,true)!=5,"전체 hides the delete button");
        const auto raster_before=raster_calls,uploads_before=panel_uploads;
        for(int frame_index=0;frame_index<30;++frame_index){hover=frame_index%2?1000+frame_index%7:40+frame_index%static_cast<int>(tabs);animation_at=GetTickCount64()-16;frame();}
        scrolling.wheel(120,max_scroll);for(int frame_index=0;frame_index<20;++frame_index){animation_at=GetTickCount64()-16;frame();}
        check(raster_calls==raster_before && panel_uploads==uploads_before && scrolling.shown>0,"row and tab hover and row scrolling reuse the rasters");
        const Rect first=row_rect(rp,0,scrolling.shown,tabs);
        check(widget(rp.x+200,rows_rect(rp,tabs).y+5,true)==1000+static_cast<int>((5+scrolling.shown)/kRowPitch) && first.y<rows_rect(rp,tabs).y,"row hit targets follow the scroll");
        hover=armed=0;scrolling.reset();
        {   // local235 (user 2026-11-18): 로그 (log_view) has no detail panel; the rows run to its bottom edge and take its clicks
            Model lm=rm;lm.log_view=true;++lm.generation;publish(lm,true,false);opened_at=GetTickCount64()-300;hover=armed=0;frame();
            const Rect tall=rows_rect(rp,tabs,true);
            check(tall.y==rows_rect(rp,tabs).y && tall.y+tall.h==detail.y+detail.h && max_scroll==22*kRowPitch-static_cast<int>(tall.h),"로그: the rows reach the detail panel's bottom edge and scroll over every row");
            check(widget(detail.x+40,detail.y+40,true)>=1000 && widget(detail.x+40,detail.y+40,true)<1022,"로그: the former detail area holds rows (hit targets)");
            c->CopyResource(readback,back);check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"log view preview mapped");
            for(unsigned y=0;y<1080;++y)memcpy(pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,1920*4);c->Unmap(readback,0);
            bitmap("advisor_report_log_preview.bmp",pixels,1920,1080);
            ++rm.generation;publish(rm,true,false);opened_at=GetTickCount64()-300;hover=armed=0;frame();
            check(max_scroll==22*kRowPitch-(kRowsHeight-kTabHeight-kTabGap) && widget(detail.x+40,detail.y+40,true)==9,"a topic tab: the detail panel is back");
        }
        {   // local222 detail text in its own window (long diplomacy message, income table) and clicks through the real input path
            const int saved_w=unified_overlay::buffer_width,saved_h=unified_overlay::buffer_height;
            HWND report_input=CreateWindowExW(0,L"STATIC",L"report input fixture",WS_POPUP,0,0,1920,1080,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
            check(report_input!=nullptr,"hidden report input fixture window");unified_overlay::buffer_width=1920;unified_overlay::buffer_height=1080;
            auto at_point=[](float x,float y){return MAKELPARAM(static_cast<int>(x),static_cast<int>(y));};
            const std::wstring keep_body=rm.detail_body;const unsigned keep_selected=rm.selected;
            std::wstring long_text=L"전령\n보고드립니다.";
            for(int i=1;i<=14;++i)long_text+=L"\n"+std::to_wstring(i)+L"번째 전갈: 유도군의 사자가 조조님께 동맹을 청하며 예물 목록을 올렸습니다.";
            rm.detail_body=long_text;++rm.generation;publish(rm,true,false);opened_at=GetTickCount64()-300;hover=armed=0;frame();
            const Rect tw=detail_text_rect(rp,detail_has_face(rm));
            D3D11_TEXTURE2D_DESC dd{};if(detail_texture)detail_texture->GetDesc(&dd);
            check(detail_view && dd.Width==static_cast<UINT>(tw.w) && detail_max>0 && detail_height==detail_max+static_cast<int>(tw.h),"a long detail gets its own taller texture and a scroll range");
            const auto rasters=raster_calls;
            check(input(report_input,WM_MOUSEWHEEL,MAKEWPARAM(0,static_cast<WORD>(-WHEEL_DELTA)),at_point(tw.x+tw.w/2,tw.y+tw.h/2)),"the wheel over the detail text is consumed");
            for(int frame_index=0;frame_index<300 && (frame_index<20 || detail_scroll.active());++frame_index){animation_at=GetTickCount64()-16;frame();}   // until it settles
            check(detail_scroll.shown>0 && !detail_scroll.active() && scrolling.shown==0 && raster_calls==rasters,"the wheel over the detail text scrolls the detail only, without a raster");
            c->CopyResource(readback,back);check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"detail scroll preview mapped");
            for(unsigned y=0;y<1080;++y)memcpy(pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,1920*4);c->Unmap(readback,0);
            bitmap("advisor_report_detail_preview.bmp",pixels,1920,1080);
            const Rect rows=rows_rect(rp,tabs);const double detail_before=detail_scroll.shown;
            check(input(report_input,WM_MOUSEWHEEL,MAKEWPARAM(0,static_cast<WORD>(-WHEEL_DELTA)),at_point(rows.x+300,rows.y+60)),"the wheel over the rows is consumed");
            for(int frame_index=0;frame_index<20;++frame_index){animation_at=GetTickCount64()-16;frame();}
            check(scrolling.shown>0 && detail_scroll.shown==detail_before && raster_calls==rasters,"the wheel over the rows scrolls the rows only");
            rm.selected=(keep_selected+1)%static_cast<unsigned>(rm.rows.size());publish(rm,true,false);
            check(detail_scroll.shown==0 && detail_scroll.target==0,"another row's detail starts at the top");
            rm.detail_body=L"• 10일차 · "+income;publish(rm,true,false);frame();
            check(detail_view && detail_height>=static_cast<int>(tw.h),"an income table is drawn in the detail window");
            // local232 (user 2026-11-18 "좌하단의 그 전체내역 글자가 너무 커서 … 레이아웃에 맞춰서 넘치지 않게"): the small table fits, no scroll
            check(detail_max==0,"the income table fits the detail window in the small detail type (no scroll range)");
            c->CopyResource(readback,back);check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"income detail preview mapped");   // local232
            for(unsigned y=0;y<1080;++y)memcpy(pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,1920*4);c->Unmap(readback,0);
            bitmap("advisor_report_income_detail_preview.bmp",pixels,1920,1080);
            rm.selected=keep_selected;rm.detail_body=keep_body;publish(rm,true,false);scrolling.reset();detail_scroll.reset();hover=armed=0;frame();
            unsigned seen=0;
            const Rect row2=row_rect(rp,2,0,tabs);const LPARAM row2_point=at_point(row2.x+300,row2.y+row2.h/2);
            check(input(report_input,WM_LBUTTONDOWN,0,row2_point) && armed==1002,"a press on row 2 arms it");
            check(input(report_input,WM_LBUTTONUP,0,row2_point) && take(seen)==1002 && seen==rm.generation && !GetCapture(),"down and up on row 2 post 1002 through the real input path");
            const Rect tab0=tab_rect(rp,0,tabs);const LPARAM tab_point=at_point(tab0.x+tab0.w/2,tab0.y+tab0.h/2);
            check(input(report_input,WM_LBUTTONDOWN,0,tab_point) && input(report_input,WM_LBUTTONUP,0,tab_point) && take(seen)==40,"down and up on the first tab post 40");
            const Rect tab8=tab_rect(rp,8,tabs);const LPARAM tab8_point=at_point(tab8.x+tab8.w/2,tab8.y+tab8.h/2);   // local229: the second line
            check(input(report_input,WM_LBUTTONDOWN,0,tab8_point) && input(report_input,WM_LBUTTONUP,0,tab8_point) && take(seen)==48,"down and up on a second-line tab post its own number");
            const Rect row1=row_rect(rp,1,0,tabs);
            input(report_input,WM_LBUTTONDOWN,0,at_point(row1.x+300,row1.y+row1.h/2));
            check(input(report_input,WM_MOUSEMOVE,0,at_point(row1.x+300,row1.y+row1.h/2-20)) && scrolling.dragging,"moving a pressed row 20px drags the rows");
            check(input(report_input,WM_LBUTTONUP,0,at_point(row1.x+300,row1.y+row1.h/2-20)) && take(seen)==0 && scrolling.shown>0 && !GetCapture(),"a press that scrolls the rows selects nothing");
            scrolling.reset();hover=armed=0;DestroyWindow(report_input);unified_overlay::buffer_width=saved_w;unified_overlay::buffer_height=saved_h;frame();
        }
        {   // local222 row faces: synthetic 512x512 BC3 faces (flat colours, 4 mip levels) offered one at a time, copied by draw()
            auto bc3_face=[&](unsigned short colour)->ID3D11Texture2D * {
                D3D11_TEXTURE2D_DESC fd{};fd.Width=fd.Height=512;fd.MipLevels=4;fd.ArraySize=1;fd.Format=DXGI_FORMAT_BC3_UNORM;fd.SampleDesc.Count=1;fd.Usage=D3D11_USAGE_DEFAULT;fd.BindFlags=D3D11_BIND_SHADER_RESOURCE;
                std::vector<std::vector<unsigned char>> levels(4);D3D11_SUBRESOURCE_DATA init[4]{};
                for(unsigned level=0;level<4;++level) {
                    const unsigned blocks=(512u>>level)/4;levels[level].assign(blocks*blocks*16,0);
                    for(unsigned b=0;b<blocks*blocks;++b){unsigned char *k=levels[level].data()+b*16;k[0]=k[1]=255;k[8]=k[10]=static_cast<unsigned char>(colour&255);k[9]=k[11]=static_cast<unsigned char>(colour>>8);}
                    init[level].pSysMem=levels[level].data();init[level].SysMemPitch=blocks*16;
                }
                ID3D11Texture2D *t=nullptr;check(SUCCEEDED(d->CreateTexture2D(&fd,init,&t)),"synthetic BC3 face created");return t;
            };
            rm.rows[4].person=101;rm.rows[3].person=103;rm.rows[rm.selected].person=7;   // two rows on screen (six rows with two tab lines), the chosen messenger
            ++rm.generation;publish(rm,true,false);opened_at=GetTickCount64()-300;frame();
            const auto faces_raster_before=raster_calls;
            struct TestFace {unsigned first;unsigned short second;};
            const TestFace faces[]{{101,0xF800},{103,0x07E0},{7,0x001F}};
            for(const auto &f:faces) {
                check(!row_face_busy() && !row_face_ready(f.first),"one face offer at a time, none copied yet");
                ID3D11Texture2D *t=bc3_face(f.second);check(offer_row_face(t,f.first) && row_face_busy() && !offer_row_face(t,f.first),"a second offer waits for the first to be copied");
                frame();check(row_face_ready(f.first) && !row_face_busy(),"draw copies the offered face and tells the UI thread");
            }
            check(raster_calls==faces_raster_before,"a face arriving is a quad, not a raster");
            c->CopyResource(readback,back);check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"faces preview mapped");
            for(unsigned y=0;y<1080;++y)memcpy(pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,1920*4);c->Unmap(readback,0);
            bitmap("advisor_report_faces_preview.bmp",pixels,1920,1080);
            auto at=[&](Rect r){return pixels[static_cast<int>(r.y+r.h/2)*1920+static_cast<int>(r.x+r.w/2)]&0xffffffu;};
            check(at(face_rect(rp,4,0,tabs))==0xff0000u && at(face_rect(rp,3,0,tabs))==0x00ff00u,"each row's face fills its square (the mip 3 head crop)");
            check(at(detail_face_rect(rp))==0x0000ffu && at(face_rect(rp,rm.selected,0,tabs))==0x0000ffu,"the selected row's face also fills the detail square");
            check(at(face_rect(rp,5,0,tabs))!=0xff0000u && at(face_rect(rp,5,0,tabs))!=0x00ff00u,"a row without a person keeps its drawn initial");
            {   // local224: a face-file head (96 + 48 px RGBA) goes the same way and fills its square
                std::vector<unsigned char> file_head(face_files::kPixelBytes);
                for(size_t i=0;i<file_head.size();i+=4){file_head[i]=255;file_head[i+1]=255;file_head[i+2]=0;file_head[i+3]=255;}
                rm.rows[1].person=111;++rm.generation;publish(rm,true,false);frame();
                check(!offer_row_face_pixels(file_head.data(),file_head.size()-4,111),"a head of the wrong size is refused");
                check(offer_row_face_pixels(file_head.data(),file_head.size(),111) && row_face_busy() && !offer_row_face_pixels(file_head.data(),file_head.size(),111),"a file head takes the one offer slot too");
                frame();check(row_face_ready(111) && !row_face_busy(),"draw makes the file head's texture and tells the UI thread");
                c->CopyResource(readback,back);check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"file face mapped");
                for(unsigned y=0;y<1080;++y)memcpy(pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,1920*4);c->Unmap(readback,0);
                check(at(face_rect(rp,1,0,tabs))==0xffff00u,"the file head fills its row square");
            }
            {   // local229 glyph warm-up: the face worker's call draws with its own fonts and leaves the overlay's fonts alone
                HFONT before[8];for(unsigned k=0;k<8;++k)before[k]=fonts[k];
                std::wstring words=L"전체 소식 · 인사 이동 · 세력 흥망 · 영토 변화 0123456789";
                unsigned drawn=0;std::thread worker([&]{drawn=warm_glyphs(words,0xFFu);});worker.join();
                bool same=true;for(unsigned k=0;k<8;++k)same=same && before[k]==fonts[k];
                check(drawn==words.size() && same && warm_glyphs(std::wstring(),0xFFu)==0,"warm_glyphs on another thread draws every character and touches no overlay font");
            }
            forget_row_faces();check(!row_face_ready(101),"a world change forgets the faces at once");frame();
            check(!row_face_ready(101) && !row_faces[0].view,"draw drops the old textures");
        }
        publish(m,true,false);opened_at=GetTickCount64()-300;frame();
    }
    portrait_attempt_at=0;request_portrait({10,10,88,88},4);frame();
    for(int attempt=0;attempt<60 && !captured(4);++attempt){c->Flush();Sleep(2);frame();}
    check(captured(4),"asynchronous portrait validation completes on a later Present");
    // Warmed panel must never raster or upload for hover, armed or scrolling.
    portrait_attempt_at=GetTickCount64();InterlockedExchange(&portrait_requested,0);hover=armed=0;badge_at=0;
    head=HeadMotion{};opened_at=GetTickCount64()-300;frame();
    const auto preview_body=m.body;
    for(int row=0;row<320;++row)m.body+=L"\n• 긴 보고의 스크롤과 본문 가림을 검사합니다.";
    ++m.generation;publish(m,true);opened_at=GetTickCount64()-300;frame();
    D3D11_TEXTURE2D_DESC body_desc{};body_texture->GetDesc(&body_desc);
    check(body_desc.Width==1048 && body_desc.Height==8192 && max_scroll==8192-618,"body texture is bounded to 8192 pixels and scroll range matches its visible content");
    auto raster_before=raster_calls,uploads_before=panel_uploads;
    for(int frame_index=0;frame_index<60;++frame_index)frame();
    check(raster_calls==raster_before && panel_uploads==uploads_before,"sixty stationary frames perform zero GDI rasters and zero panel uploads");
    for(int frame_index=0;frame_index<60;++frame_index){hover=2+frame_index%6;armed=frame_index%2?hover:0;scrolling.wheel(80,max_scroll);animation_at=GetTickCount64()-16;frame();}
    check(raster_calls==raster_before && panel_uploads==uploads_before && scrolling.shown>0,"hover, pressed controls and actual smooth scrolling reuse all three raster layers");
    hover=armed=0;scrolling.shown=scrolling.target=4000;frame();
    c->CopyResource(readback,back);check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"scrolled panel readback");
    Rect scrolled_panel=panel_rect(head.x),reading=body_rect(scrolled_panel);
    auto sampled=[&](float x,float y){return *reinterpret_cast<const unsigned *>(static_cast<const unsigned char *>(mapped.pData)+static_cast<int>(y)*mapped.RowPitch+static_cast<int>(x)*4);};
    unsigned header_pixel=sampled(scrolled_panel.x+160,scrolled_panel.y+100);
    unsigned footer_pixel=sampled(scrolled_panel.x+160,scrolled_panel.y+scrolled_panel.h-40);
    std::vector<unsigned> clipped_pixels(1920*1080);
    for(unsigned y=0;y<1080;++y)memcpy(clipped_pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,1920*4);
    c->Unmap(readback,0);
    const unsigned paper_pixel=sampled(reading.x+reading.w-6,reading.y+reading.h/2)&0xffffffu;   // body background (translucent navy over the dimmed scene), no text there
    // local228: the body is the panel's own fill inside a gold rule (the original list window has no separate paper), so the header and
    // footer samples can share its colour; they must still lie outside the reading viewport.
    (void)header_pixel;(void)footer_pixel;(void)paper_pixel;
    check(scrolled_panel.y+100<reading.y && scrolled_panel.y+scrolled_panel.h-40>=reading.y+reading.h,"Claude 2026-10-28: 종이 영역 밖 표본 — the header and footer samples lie outside the reading viewport");
    // Draw the identical production frame with only ScissorEnable changed.
    auto *enabled_scissor=scissor_state;scissor_state=raster_state;frame();scissor_state=enabled_scissor;
    c->CopyResource(readback,back);check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"unclipped comparison frame mapped");
    for(float row:{reading.y-8,reading.y+reading.h+8}){
        unsigned leaking_glyphs=0;const int edge=static_cast<int>(reading.x+reading.w-6);
        const unsigned unclipped_paper=sampled(static_cast<float>(edge),row)&0xffffffu,clipped_paper=clipped_pixels[static_cast<size_t>(row)*1920+edge]&0xffffffu;
        for(int x=static_cast<int>(reading.x);x<static_cast<int>(reading.x+reading.w);++x){
            unsigned unclipped=sampled(static_cast<float>(x),row)&0xffffffu;
            unsigned clipped=clipped_pixels[static_cast<size_t>(row)*1920+x]&0xffffffu;
            if(unclipped!=unclipped_paper){++leaking_glyphs;check(clipped==clipped_paper,"scissor removes glyph pixels immediately outside the reading viewport");}
        }
        check(leaking_glyphs>0,"Claude 2026-10-28: 종이 영역 밖 표본 — disabling scissor exposes text above and below the reading viewport");
    }
    c->Unmap(readback,0);frame();
    hover=armed=0;scrolling.reset();
    collecting_ended_at=0;was_collecting=false;auto copies_before=scene_copies;
    for(int frame_index=0;frame_index<60;++frame_index)frame();
    check(scene_copies==copies_before,"normal player standby performs no stable-scene copies");
    m.collecting=true;publish(m,true);copies_before=scene_copies;for(int i=0;i<3;++i)frame();check(scene_copies==copies_before+3,"collecting copies one clean scene each frame");
    m.collecting=false;publish(m,true);copies_before=scene_copies;for(int i=0;i<3;++i)frame();check(scene_copies==copies_before+3,"eight-second post-collection window copies each frame");
    collecting_ended_at=GetTickCount64()-8001;copies_before=scene_copies;frame();check(scene_copies==copies_before,"clean-scene copies stop after eight seconds");
    mask_report(true);copies_before=scene_copies;frame();frame();check(scene_copies==copies_before+2,"masked frames retain one restoration copy each frame");mask_report(false);copies_before=scene_copies;frame();frame();check(scene_copies==copies_before+2 && !flag(&report_tail),"exactly two tail frames retain restoration copies");
    copies_before=scene_copies;frame();check(scene_copies==copies_before,"no scene copies after the tail outside the report window");
    m.open=false;publish(m,true);closing=false;badge_at=0;head=HeadMotion{};scrolling.reset();frame();
    auto idle_quads=quad_calls,idle_rasters=raster_calls,idle_uploads=panel_uploads,idle_copies=scene_copies;
    for(int i=0;i<10;++i)frame();
    check(quad_calls==idle_quads+20 && raster_calls==idle_rasters && panel_uploads==idle_uploads && scene_copies==idle_copies,"closed stationary bubble draws only head and badge, with no raster/upload/scene copy");
    check(draw_us>=0 && draw_max_us>=draw_us && present_us>0 && present_max_us>=present_us,"QPC draw and Present interval metrics publish recent/max microseconds");
    // Real WndProc path in a hidden fixture-owned window, with virtual 1:1 pixels.
    HWND drag_window=CreateWindowExW(0,L"STATIC",L"drag UI fixture",WS_POPUP,0,0,1920,1080,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    check(drag_window!=nullptr,"hidden drag fixture window");unified_overlay::buffer_width=1920;unified_overlay::buffer_height=1080;
    m.open=false;publish(m,true);closed_at=GetTickCount64()-200;frame();head=HeadMotion{};
    check(input(drag_window,WM_LBUTTONDOWN,0,MAKELPARAM(74,1000)) && GetCapture()==drag_window,"head press captures pointer");
    check(flag(&wheel_block) && flag(&block_buttons),"head press blocks DI wheel and left button");
    check(input(drag_window,WM_MOUSEMOVE,0,MAKELPARAM(81,1000)) && !head.dragging,"under-eight-pixel head motion is consumed without dragging");
    check(input(drag_window,WM_LBUTTONUP,0,MAKELPARAM(81,1000)) && take(generation)==1 && !GetCapture(),"short head gesture posts exactly one tap and releases capture");
    input(drag_window,WM_LBUTTONDOWN,0,MAKELPARAM(74,1000));check(input(drag_window,WM_MOUSEMOVE,0,MAKELPARAM(82,1000)) && head.dragging,"eight-pixel move starts a drag and consumes map input");
    check(!input(drag_window,WM_CAPTURECHANGED,0,reinterpret_cast<LPARAM>(drag_window)) && head.pressed && head.dragging && capture_window==drag_window && GetCapture()==drag_window,"recapture by the same window keeps the active head drag and passes the notification through");
    check(input(drag_window,WM_MOUSEMOVE,0,MAKELPARAM(1700,40)) && head.x==1700 && head.y==110,"head follows pointer and clamps top y");
    check(input(drag_window,WM_LBUTTONUP,0,MAKELPARAM(1700,40)) && take(generation)==0 && head.snapping,"drag release posts no action and starts edge spring");
    check(input(drag_window,WM_MOUSEMOVE,0,MAKELPARAM(900,500)) && input(drag_window,WM_LBUTTONUP,0,MAKELPARAM(900,500)),"snap motion and release cannot reach the map");
    for(int i=0;i<22;++i)head.advance(1.0/60);check(head.x==1846 && head.y==110 && !head.snapping,"WndProc gesture settles at the right edge within 367ms");
    Rect dynamic_panel=panel_rect(head.x);check(dynamic_panel.x+dynamic_panel.w==head.x-68,"right-snapped panel is anchored left of head");
    for(unsigned id=2;id<=7;++id){Rect item=control(id,dynamic_panel);check(widget(item.x+item.w/2,item.y+item.h/2,true)==static_cast<int>(id),"dynamic control hit box matches its drawing rectangle");}
    m.open=true;publish(m,true);opened_at=GetTickCount64()-300;frame();
    m.open=false;publish(m,true);closed_at=GetTickCount64();
    check(closing && !input(drag_window,WM_LBUTTONDOWN,0,MAKELPARAM(20,1040)) && !input(drag_window,WM_LBUTTONUP,0,MAKELPARAM(20,1040)),"during the 140ms close, map clicks outside the bubble and head pass through");
    check(input(drag_window,WM_LBUTTONDOWN,0,MAKELPARAM(1846,110)) && input(drag_window,WM_LBUTTONUP,0,MAKELPARAM(1846,110)) && take(generation)==0,"closing still consumes head clicks without posting a tap");
    Rect closing_panel=panel_rect(head.x);
    check(input(drag_window,WM_LBUTTONDOWN,0,MAKELPARAM(static_cast<int>(closing_panel.x+200),static_cast<int>(closing_panel.y+400))),"the still-visible closing bubble consumes its own clicks");
    scrolling.press(400);
    check(input(drag_window,WM_RBUTTONDOWN,0,MAKELPARAM(20,1040)) && scrolling.pressed,"an active body press still consumes outside mouse input during closing");scrolling.release();
    m.open=true;publish(m,true);opened_at=GetTickCount64()-300;
    input(drag_window,WM_LBUTTONDOWN,0,MAKELPARAM(1846,110));input(drag_window,WM_MOUSEMOVE,0,MAKELPARAM(1800,120));check(take(generation)==2,"dragging an open head posts only the existing close action");
    publish(m,false);check(!flag(&wheel_block) && !flag(&block_buttons),"hidden bubble clears DI blocking immediately");check(!head.dragging && !head.pressed && head.x==1800,"hidden bubble cancels capture and retains its last position");
    m.collecting=true;m.open=false;publish(m,true);frame();input(drag_window,WM_LBUTTONDOWN,0,MAKELPARAM(1800,120));input(drag_window,WM_LBUTTONUP,0,MAKELPARAM(1800,120));check(take(generation)==0,"collecting blocks head taps");
    input(drag_window,WM_LBUTTONDOWN,0,MAKELPARAM(1800,120));check(input(drag_window,WM_MOUSEMOVE,0,MAKELPARAM(400,1400)) && head.dragging && head.y==1000,"collecting permits pure UI drag with bottom clamp");
    check(input(drag_window,WM_CAPTURECHANGED,0,0) && head.snapping && take(generation)==0,"capture loss snaps a drag without posting a tap");
    head.advance(.36);check(head.x==74 && head.y==1000,"capture-loss drag settles on nearest left edge");
    if(GetCapture()==drag_window)ReleaseCapture();DestroyWindow(drag_window);
    m.collecting=false;m.open=true;m.body=preview_body;++m.generation;publish(m,true);opened_at=GetTickCount64()-300;badge_at=0;hover=armed=0;head=HeadMotion{};scrolling.reset();frame();
    auto preview=[&](const wchar_t *path){c->CopyResource(readback,back);check(SUCCEEDED(c->Map(readback,0,D3D11_MAP_READ,0,&mapped)),"chathead preview readback");for(unsigned y=0;y<1080;++y)memcpy(pixels.data()+y*1920,static_cast<unsigned char *>(mapped.pData)+y*mapped.RowPitch,1920*4);c->Unmap(readback,0);png(path,pixels,1920,1080);};
    preview(L"advisor_drag_left_preview.png");head.x=1846;head.y=650;frame();preview(L"advisor_drag_right_preview.png");
    // WARP rendering at the requested three target resolutions.
    for(unsigned width:{1280u,2560u,3840u}){
        auto size_desc=desc;size_desc.Width=width;size_desc.Height=width*9/16;ID3D11Texture2D *size_back=nullptr,*size_read=nullptr;
        check(SUCCEEDED(d->CreateTexture2D(&size_desc,nullptr,&size_back)),"multi-resolution WARP render target");
        std::vector<unsigned> size_pixels(size_t(width)*size_desc.Height,0xff63877cu);c->UpdateSubresource(size_back,0,nullptr,size_pixels.data(),width*4,0);
        draw(d,c,size_back,size_desc);auto size_stage=size_desc;size_stage.BindFlags=0;size_stage.Usage=D3D11_USAGE_STAGING;size_stage.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        check(SUCCEEDED(d->CreateTexture2D(&size_stage,nullptr,&size_read)),"multi-resolution WARP readback");c->CopyResource(size_read,size_back);check(SUCCEEDED(c->Map(size_read,0,D3D11_MAP_READ,0,&mapped)),"multi-resolution render mapped");
        double factor=width/1920.0;float vx=0,vy=0;int hx=static_cast<int>(head.x*factor),hy=static_cast<int>(head.y*factor);
        check(client_point(hx,hy,static_cast<int>(width),static_cast<int>(size_desc.Height),static_cast<int>(width),static_cast<int>(size_desc.Height),vx,vy) && widget(vx,vy,true)==1,"scaled head pixels and hit geometry agree");
        unsigned face_pixel=*reinterpret_cast<const unsigned *>(static_cast<const unsigned char *>(mapped.pData)+hy*mapped.RowPitch+hx*4);
        check((face_pixel&0xffffffu)==0x34485fu,"WARP head center is drawn at the transformed hit position");
        Rect panel=panel_rect(head.x);int px=static_cast<int>((panel.x+20)*factor),py=static_cast<int>((panel.y+800)*factor);
        unsigned panel_pixel=*reinterpret_cast<const unsigned *>(static_cast<const unsigned char *>(mapped.pData)+py*mapped.RowPitch+px*4);
        check((panel_pixel&0xffffffu)!=0x63877cu && panel.contains(static_cast<float>(px/factor),static_cast<float>(py/factor)),"WARP dynamic panel draw stays in its transformed rectangle");
        c->Unmap(size_read,0);size_read->Release();size_back->Release();
    }
    // 사용자 2026-10-28 입력·대기창 보정: complete outside click pair.
    HWND outside_window=CreateWindowExW(0,L"STATIC",L"outside input fixture",WS_POPUP,0,0,1920,1080,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    check(outside_window!=nullptr,"outside click fixture window");
    unified_overlay::buffer_width=1920;unified_overlay::buffer_height=1080;
    head=HeadMotion{};scrolling.reset();armed=hover=0;m.collecting=false;m.open=true;publish(m,true);closing=false;opened_at=GetTickCount64()-300;
    LPARAM outside=MAKELPARAM(1800,1040);
    check(input(outside_window,WM_LBUTTONDOWN,0,outside) && outside_click && flag(&block_buttons) && take(generation)==2,"outside DOWN posts close and blocks DI left button");
    wheel_block=1;progress_flags(false,true,false);
    check(flag(&wheel_block) && flag(&block_buttons),"player log frame updates scene flags without clearing the active wheel/button pair");
    m.open=false;publish(m,true);closed_at=GetTickCount64()-200;
    check(input(outside_window,WM_MOUSEMOVE,0,outside) && outside_click && flag(&block_buttons),"dismiss click survives native close and animation expiry until UP");
    check(input(outside_window,WM_LBUTTONUP,0,outside) && !outside_click && !flag(&block_buttons) && !take(generation),"matching outside UP consumed once without second action");
    check(!input(outside_window,WM_LBUTTONDOWN,0,outside) && !input(outside_window,WM_LBUTTONUP,0,outside),"following map click passes through closed panel");
    m.open=true;publish(m,true);opened_at=GetTickCount64()-300;closing=false;
    scrolling.press(300);scrolling.move(320,.016,1000);
    check(!input(outside_window,WM_LBUTTONDOWN,0,outside) && !outside_click && !take(generation),"active body drag preserves existing outside DOWN behavior");scrolling.reset();
    scrolling.wheel(80,1000);check(!input(outside_window,WM_LBUTTONDOWN,0,outside) && !outside_click && !take(generation),"moving wheel scroll does not outside-dismiss");scrolling.reset();
    head.pressed=head.dragging=true;check(!input(outside_window,WM_LBUTTONDOWN,0,outside) && !outside_click && !take(generation),"head drag cannot trigger outside-dismiss");head.cancel();
    wheel_block=block_buttons=1;head.pressed=true;scrolling.press(300);post_input(1,m.generation);
    player_context(false);
    check(!model.open && !closing && !is_visible() && !head.pressed && !scrolling.pressed && !flag(&wheel_block) && !flag(&block_buttons) && !take(generation),"covered native state closes model, cancels input and releases all DI blocks");
    check(!input(outside_window,WM_LBUTTONDOWN,0,MAKELPARAM(74,1000)) && !input(outside_window,WM_LBUTTONUP,0,outside),"covered panel and head pass clicks to native dialog");
    player_context(true);check(is_visible() && !model.open,"player return restores head with panel closed");
#ifndef NO_RUNTIME_LOG
    check(outside_click_counts[0]==1 && outside_click_counts[1]==1 && context_resets>0 && di_owner_checks[0]>0 && di_owner_checks[1]>0,"input correction diagnostics count accepted and rejected paths");
#endif
    DestroyWindow(outside_window);
    portrait_confirmation.present=true;forget();check(!available() && !is_visible(),"world teardown clears readiness and portrait capture");
    check(!portrait_confirmation.present,"forget clears the CPU confirmation sample");
    skins_checks(d,c,back,readback,desc);
    companion_checks(d,c,back,readback,desc);
    portrait_confirmation.present=true;release_device();check(!portrait_confirmation.present,"device release clears the CPU confirmation sample");
    c->ClearState();readback->Release();original_target->Release();back->Release();c->Release();d->Release();CoUninitialize();
    printf("{\"status\":\"advisor_overlay_warp_fixture_passed\",\"checks\":%u,\"game_launched\":false,\"live_game\":false}\n",checks);return 0;
}
