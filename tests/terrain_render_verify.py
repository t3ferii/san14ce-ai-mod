import sys as _s, os as _o; _s.path.insert(0, _o.path.dirname(_o.path.abspath(__file__))); import ga_expand  # user 2026-11-05 patch resilience: sources spell addresses as GA(GA_x)
"""User 2026-10-29 R2: mutable control-map and two authorized overlay lines."""
from pathlib import Path
import hashlib
import json
import re

P = Path(__file__).resolve().parents[1]
checks = 0

def ok(value, label):
    global checks
    checks += 1
    if not value:
        raise AssertionError(label)

def read(rel):
    return (P / rel).read_text(encoding='utf-8-sig')

overlay = (P / 'src/native_unified_overlay.inl').read_bytes().replace(b'\r\n', b'\n')   # line-ending independent (checkouts may be CRLF)
# User/Claude 2026-10-29 local49: remove only explicitly marked diagnostic blocks.
# Keep the original preimage hash and every existing R1/R2 assertion unchanged.
perf_blocks = re.findall(rb'(?m)^// perf-begin\n#ifndef NO_RUNTIME_LOG\n[\s\S]*?\n#endif\n// perf-end\n', overlay)
ok(len(perf_blocks) == overlay.count(b'// perf-begin\n') == overlay.count(b'// perf-end\n'),
   'every perf marker encloses a complete NO_RUNTIME_LOG diagnostic block')
overlay = re.sub(rb'(?m)^// perf-begin\n#ifndef NO_RUNTIME_LOG\n[\s\S]*?\n#endif\n// perf-end\n', b'', overlay)
# local322 (2026-11-24) cost ledger: COST_ORIG("...") lines before the original Present calls compile to nothing unless
# RUNTIME_COST_PROFILE (src/native_cost_profile.h), like the COST_SCOPE already in the pin; strip only those exact lines.
overlay = re.sub(rb'(?m)^[ \t]*COST_ORIG\("[^"\n]*"\);\n', b'', overlay)
# 2026-12-09: 6630db3e (officer_filter search field) added one accessor line; it is removed here so the pin below still
# proves nothing else in the overlay changed.
_bound = b'HWND bound_window(){return window;}   // officer_filter search field: the game window the overlay subclassed (swap chain OutputWindow)\n'
ok(overlay.count(_bound) == 1, 'overlay bound_window accessor present once')
overlay = overlay.replace(_bound, b'')
# 2026-12-14 refactor stage 1.5: overlay_gate's used[] is sized from services::overlay.rows (the overlay list grew with the
# Host extension points); the old fixed size is put back here so the pin below still proves nothing else changed.
_gate = b'    bool used[sizeof(services::overlay.rows)/sizeof(services::overlay.rows[0])]={};   // one per row (was 8 = the old capacity)\n'
ok(overlay.count(_gate) == 1, 'overlay gate used[] sized from the overlay rows')
overlay = overlay.replace(_gate, b'    bool used[8]={};\n')
# 2026-12-18 hireadv1218 (f5d9c24f): 등용 조언 includes its companion right after the advisor overlay; drop that one line so the pin still
# proves nothing else in the overlay changed.
_companion = '#include "native_advisor_companion.inl"   // 등용 조언: the adviser beside a recruit window\n'.encode('utf-8')
ok(overlay.count(_companion) == 1, 'overlay includes the hire-advice companion once')
overlay = overlay.replace(_companion, b'')
# W4-3 (2026-11-07): the terrain observer is a subscription of the overlay service (development/module_registry.json); the generic
# draw loop replaced the hard-coded device/upload/dirty-gate lines, so the shared overlay is pinned again without any terrain name.
terrain_subs = [s['expr'] for s in json.loads(read('development/module_registry.json'))['subscriptions'] if s['service'] == 'overlay' and s['owner'] == 'terrain_render']
ok(len(terrain_subs) == 1 and 'terrain_render::on_device(d);terrain_render::on_present(c);' in terrain_subs[0] and '&terrain_render::needs_present' in terrain_subs[0] and
   'kOverlayTerrain' in terrain_subs[0] and 'services::OverlaySub{services::kOverlayPerfTerrain,services::kGateTerrain,&terrain_render::needs_present,nullptr,' in terrain_subs[0] and
   'kOverlayContext' not in terrain_subs[0].split('[](')[0] and ',nullptr,services::kOverlayTerrain)' in terrain_subs[0],
   'one terrain subscription: device observation, upload immediately after, dirty gate probe, no context requirement and no per-frame needs filter (as the former unconditional calls), always active')
ok(b'terrain_render::' not in overlay, 'shared overlay source names no terrain renderer')
# 2026-11-16 multi-unit refactor: the two unified_overlay::install definitions lost `static` (the terrain unit calls it through
# tu_terrain_api.h); the pin is kept and proves that dropped keyword is the only change.
ok(overlay.count(b'\nvoid install() {') == 2 and b'\nstatic void install() {' not in overlay, 'both overlay install definitions are external')
# 2026-11-16 ui unit: show and take_click are called by the main unit (tu_ui_api.h); again only `static` dropped.
ok(overlay.count(b'\nvoid show(bool value) {') == 1 and overlay.count(b'\nbool take_click(){') == 1, 'overlay show/take_click are external')
ok(hashlib.sha256(overlay.replace(b'\nvoid install() {', b'\nstatic void install() {').replace(b'\nvoid show(bool value) {', b'\nstatic void show(bool value) {')
                  .replace(b'\nbool take_click(){', b'\nstatic bool take_click(){')).hexdigest() == '264419e3a46fc1b2df68da2512ab94c83ac7b12933b4dc4ed7fee2fd9926f77f',
   'shared overlay source hash matches (re-pinned 2026-11-07 for the overlay service loop; 2026-11-16 only `static` dropped from install, show, take_click)')
ok(b'} else current->Release();\n    for(unsigned i=0;i<services::overlay.count;++i) {' in overlay, 'observers run right after device acquisition')
native = read('src/native_terrain_render.inl')
from hub_text import hub_text   # 2026-11-16 multi-unit refactor: hub = native_core.inl + native_patch_core.inl + native_adapter.cpp
adapter = hub_text(P)
split = read('src/native_split_install.inl')
terrain = read('src/native_terrain_edit.inl')
import registry_text as R   # W5: includes come from the generated per-DLL lists
ok(R.hosts('native_terrain_render.inl')==['convenience'], 'observer absent from combat compilation')
ok('CreateTexture2DSlot=5' in native, 'COM ABI slot five')
ok('InterlockedCompareExchangePointer(table+CreateTexture2DSlot' in native, 'atomic publication preserves competing owner')
# User 2026-10-29: a forwarding game-folder proxy may own the basename;
# the actual implementation and vtable must both belong to the system path.
ok('GetModuleHandleW(L"d3d11.dll")' not in native and 'data!=code' in native and
   'GetModuleFileNameW(code,path,MAX_PATH)' in native and
   'GetSystemDirectoryW(system,MAX_PATH)' in native and
   'L"\\\\d3d11.dll"' in native and '_wcsicmp(path,system)' in native,
   'actual code/table module must match system D3D11 path, independently of proxy basename')
ok('unsigned char bytes[16]' in native and 'memcmp(bytes,reinterpret_cast<void *>(original),sizeof(bytes))' in native, 'original bytes checked before publication')
ok('s.table[CreateTexture2DSlot]!=reinterpret_cast<void *>(&create_texture_2d)' in native, 'foreign slot fails guard')
ok('memcmp(s.bytes,reinterpret_cast<void *>(s.original),sizeof(s.bytes))' in native, 'saved original bytes rechecked')
ok('split_terrain_render_slot={terrain_render::CreateTexture2DSlot,&terrain_render_guards_match,&terrain_render::restore}' in split, 'convenience registration owns slot, guard and restoration')
ok('split_disable(terrain_render::permitted,28)' in split, 'renderer guard isolated from terrain editing')
rollback = split.split('static void split_rollback() {', 1)[1].split('static bool split_prepare()', 1)[0]
ok(rollback.index('split_terrain_render_slot.restore();') < rollback.index('if(!split_install.attempted)return;'), 'runtime rollback also handles pending split publication')
ok('struct Lifetime {~Lifetime(){restore();}};' in native, 'DLL lifetime restores owned slot')
ok('InterlockedCompareExchangePointer(s.table+CreateTexture2DSlot,reinterpret_cast<void *>(s.original),reinterpret_cast<void *>(&create_texture_2d))' in native, 'restore never overwrites foreign owner')
ok('if(!active()) {if(probe_on() || season_bake::on())install_device(dev,false);return;}' in native and 'enabled && terrain_core_group() && terrain_core_on()' in native, 'terrain engine service gates installation')
ok('#define SAN14_TERRAIN_CORE_USERS (mod_features.terrain_edit || (mod_features.season_tiles && season_tiles_runnable) || mod_features.scenario_editor)' in hub_text(P) and '#define SAN14_TERRAIN_CORE_GROUP (mod_features.convenience || mod_features.scenario_editor)' in hub_text(P),
   'terrain engine users: 부동산 개발, or 4계절 disaster tiles while the season rules can run (interop 2026-11-16), or the scenario editor without the convenience group (2026-12-04)')
# interop 2026-11-16: off / DLL absent = original. The season tiles join the engine only after can_run() at the first guard pass,
# decided before any terrain guard or install, and a failed rules install takes them out again.
_split = (P / 'src' / 'native_split_install.inl').read_text(encoding='utf-8-sig')
_guards = _split.split('static void split_feature_guards() {', 1)[1]
ok('season_tiles_runnable=f.season_tiles && season_rules::can_run();' in _guards and
   _guards.index('season_rules::can_run()') < _guards.index('terrain_core_on()'), 'season tiles engine user decided before the terrain guards')
_modpack = (P / 'src' / 'native_modpack_dll.inl').read_text(encoding='utf-8-sig')
ok('\nvoid install() {if(!install_rules())season_tiles_runnable=false;}' in _modpack and   # external since the 2026-11-16 ui unit
   'GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES' in _modpack.split('\nbool can_run() {', 1)[1].split('\n}', 1)[0],
   'missing SAN14_ModPack.dll or a failed rules install leaves the engine as with 부동산 개발 off')

# User 2026-10-29 local36: initialized assets only; all large BC share the quota.
ok('MaxTextures=64' in native and 'record_count<MaxTextures' in native and
   'MaxBCTextures=4' in native and 'bc_count<MaxBCTextures' in native,
   '64 total records with a shared four-record BC quota')
ok('d.Width>=1024 && d.Height>=1024' in native and
   '(format>=70 && format<=84) || (format>=94 && format<=99)' in native and
   '!bc_format(d.Format) || d.Width>=4096' in native and 'initial && initial[0].pSysMem' in native,
   'initialized large assets only; BC formats require width at least 4096')
ok('desc->MipLevels*1000u+desc->ArraySize,desc->Height,desc->CPUAccessFlags*100000u+desc->MiscFlags' in native and
   'if(saved_count==MaxTextures)log_event("terrain_texture_full",saved_count,0,0)' in native,
   'height and array size packed as specified; full event only on final saved record')
# User/Claude 2026-10-29 local54: add verified mask capture to the same native call; retain ordering assertions.
# User 2026-10-29 R2b permits Copy/Map only in the diagnostic one-pixel reader.
native_scan = native
for forbidden in ['WriteProcessMemory', 'CreateRemoteThread', 'fn<', 'world()', '->GetDesc(']:
    ok(forbidden not in native_scan, 'no texture/game mutation or original game call: ' + forbidden)
wrapper = native.split('static HRESULT STDMETHODCALLTYPE create_texture_2d(', 1)[1].split('static bool guards_locked()', 1)[0]
# local322 (2026-11-24): the native call sits in its own {COST_ORIG(...); result=original(...);} block (no-op unless RUNTIME_COST_PROFILE).
ok('{COST_ORIG("create_texture_2d:original");' in wrapper, 'native create call wrapped only by the cost-ledger scope')
ok(wrapper.index('result=original(dev,(capture || height_capture || mask_capture || shade_capture || small_capture || backdrop_capture || season_kind>=0)?&writable:desc,create_initial,out);}') < wrapper.index('#ifndef NO_RUNTIME_LOG\n    if(SUCCEEDED'), 'native create/retry completes before observation')
ok('return result;' in wrapper, 'native HRESULT returned unchanged')
# map1223-73: the start screens' picture: a refused writable copy is made again exactly as the game asked.
ok('if(FAILED(result))result=original(dev,desc,initial,out);' in wrapper.split('    if(backdrop_capture) {', 2)[-1][:200], 'backdrop capture falls back to the native create')
ok('GetCurrentThreadId()' in wrapper and 'true,GetCurrentThreadId()' in wrapper, 'creation thread retained internally for initialized assets')
ok('UINT words[4]' in wrapper and 'memcpy(words,initial[0].pSysMem,sizeof(words))' in wrapper and
   wrapper.index('result=original(dev,(capture || height_capture || mask_capture || shade_capture || small_capture || backdrop_capture || season_kind>=0)?&writable:desc,create_initial,out);}') < wrapper.index('memcpy(words,'),
   'exactly four u32 input words copied after native call, accepting unaligned input')
ok('log_event("terrain_texture_data",words[0],words[1],words[2])' in wrapper and
   'log_event("terrain_texture_pitch",pitch,desc->Format,words[3])' in wrapper and
   'pitch=initial[0].SysMemPitch' in wrapper,
   'all 16 fingerprint bytes and first subresource pitch logged through shared logger')
ok('terrain_render::before_world_change();' in terrain.split('static void before_world_change()', 1)[1], 'existing load boundary connected before empty edit early return')
ok('#ifndef NO_RUNTIME_LOG\nstruct TextureRecord' in native and '#ifndef NO_RUNTIME_LOG\n    if(SUCCEEDED' in native, 'release omits records and logs')
entry = json.loads(read('development/features.json'))['modules']['terrain-edit']
ok('terrain-render' in entry['tests'] and 'src/native_terrain_render.inl' in entry['sources'], 'feature route registered')
ok(json.loads(read('development/features.json'))['routes']['terrain-render'].get('steps'), 'route steps registered in features.json')
# User 2026-10-29 R1b: install on the existing initialization worker, before UI.
activate = split.split('static void split_activate() {', 1)[1]
import registry_text as R
ok('(terrain_render::install_early(),true)' in R.row('terrain_render_early') and R.table().count('terrain_render::install_early()') == 1 and
   activate.count('split_run_modules();') == 1 and
   activate.index('InterlockedExchange(&enabled,1);') < activate.index('split_run_modules();') and
   R.index('terrain_render_early') < R.index('progress_native'),
   'one early call immediately in initial convenience activation (first rows of the registry), after enabled gate')
loader = read('src/module_loader.cpp')
worker = loader.split('static DWORD WINAPI initialize_modules(LPVOID) {', 1)[1].split('BOOL WINAPI DllMain', 1)[0]
ok('CreateThread(nullptr,0,initialize_modules' in loader and
   worker.index('load_module(L"SAN14_Convenience.dll")') < worker.index('start(split_module_abi,api);') and
   'start(' not in loader.split('BOOL WINAPI DllMain', 1)[1],
   'loader worker calls convenience initializer after LoadLibrary returns, outside DllMain')
ok('initialize(nullptr);' in adapter.split('SAN14ConvenienceInitialize', 1)[1].split('#endif', 1)[0] and
   'terrain_render::install_early' not in adapter.split('BOOL WINAPI DllMain', 1)[1],
   'convenience initializer runs install flow, DllMain does not invoke early probe')
early = native.split('\nvoid install_early() {', 1)[1].split('\nvoid on_device(', 1)[0]   # 2026-11-16: external (tu_terrain_api.h)
ok('LoadLibraryW(system)' in early and 'GetProcAddress(library,"D3D11CreateDevice")' in early and
   'D3D_DRIVER_TYPE_HARDWARE' in early and 'D3D11CreateDeviceAndSwapChain' not in native and 'CreateWindow' not in native,
   'early probe uses system hardware device without a window or swapchain')
ok('if(!early)dev->AddRef();' in native and 'early?nullptr:dev' in native and
   'if(temporary)temporary->Release();' in early,
   'temporary device is not retained by slot and is always released')
ok('if(rejected && !early)permitted=false;' in native and 'if(!installed)FreeLibrary(library);' in early,
   'probe failure releases its library and leaves late installation eligible')
ok('log_event("terrain_texture_hook",early?2:1,0,0)' in native and
   'log_event("terrain_texture_table",static_cast<unsigned>(match),0,0)' in native and 'table==early_table?1:0' in native,
   'early reason two and game-vtable identity diagnostics')
print(json.dumps({'terrain_render_source_checks': checks, 'failed': 0}))

# Every panel keeps its original independent visibility gate in draw_locked.
text = overlay.decode('utf-8-sig')
briefing_subs = [s['expr'] for s in json.loads(read('development/module_registry.json'))['subscriptions'] if s['service'] == 'overlay' and s['owner'] == 'advisor_briefing']
ok(len(briefing_subs) == 1 and 'kOverlayContext|services::kOverlayWindow' in briefing_subs[0] and '&briefing_overlay::needs_draw,&briefing_overlay::needs_draw' in briefing_subs[0],
   'panel visibility guard preserved: the briefing subscription needs a context, a bound window and needs_draw (service loop below)')
for condition in ['if((sub.flags&services::kOverlayContext) && !context)continue;', 'if(sub.needs && !sub.needs())continue;',
                  'if((sub.flags&services::kOverlayWindow) && !bind(swap.OutputWindow))continue;',
                  'if(context && read_flag(&visible) && next.width>0 && next.height>0)']:
    ok(condition in text, 'panel visibility guard preserved: ' + condition)
ok('InterlockedCompareExchange(&present_pending,0,0)' in native,
   'needs_present reads atomic flag without SRW lock')
ok('ctrl_texture && dirty_count && !render_failed?1:0' in native,
   'atomic flag requires both a retained texture and dirty cells')
ok('std::vector<unsigned> original_ctrl,shadow_ctrl' in native and
   'initial[0].SysMemPitch,CtrlPitch' in native, 'separate original/shadow maps with pitched row copies')
ok('if(install_present)unified_overlay::install();' in terrain and
   'sync_render();' in read('src/native_terrain_edit_save.inl'), 'UI/load host installs Present after capture')
ok('terrain_render::mark(hex,terrain,original);' in terrain and
   'terrain_render::mark(c.hex,c.next,c.original);' in read('src/native_terrain_edit_save.inl'), 'apply and save restore deliver goals')
for r in ['log_event("terrain_render_capture",desc->Format,saved?1:0,0)',
          'log_event("terrain_render_present",1,0,0)',
          'log_event("terrain_render_upload",cells,pixels,work_counts)']:   # local268: third field = work texture counts
    ok(r in native, 'required diagnostic: ' + r)
print(json.dumps({'terrain_render_r2_source_checks': checks, 'failed': 0}))

# R2b: local37 uploads alone did not change the displayed terrain.
reader = native.split('#ifndef NO_RUNTIME_LOG\n// Diagnostic only,', 1)[1].split('\n#endif', 1)[0]
ok('context->CopySubresourceRegion(readback_texture,0,0,0,0,ctrl_texture,0,&pixel)' in reader and
   'context->Map(readback_texture,0,D3D11_MAP_READ,0,&mapped)' in reader and
   'context->Unmap(readback_texture,0)' in reader, 'one-pixel synchronous GPU copy/read/unmap is diagnostic only')
ok('log_event("terrain_render_readback",hex,value,expected)' in reader and
   'if(written && cells==0)readback_locked(context,hex)' in native, 'only first uploaded cell is read and compared per frame')
ok('native_create(ctrl_device,&d,nullptr,&readback_texture)' in reader, 'staging creation bypasses wrapper lock re-entry')
ok('D3D11_USAGE_STAGING' in reader and 'D3D11_CPU_ACCESS_READ' in reader and
   'd.Width=d.Height=d.MipLevels=d.ArraySize=d.SampleDesc.Count=1' in reader, 'staging is one pixel, read-only CPU access')
ok('if(readback_texture){readback_texture->Release();readback_texture=nullptr;}' in native, 'readback resource released with captured resource')
boundary = native.split('static void before_world_change()', 1)[1].split('\nvoid restore()', 1)[0]
ok('clear_queue_locked()' in boundary and 'clear_targets_locked()' not in boundary, 'R2b world boundary retains targets')
ok('world_transition && goal==RestoreOriginal' in native, 'CPU world rollback cannot erase retained render targets')
ok('patched={shadow.data(),CtrlPitch,0}' in wrapper and 'write_cell(shadow,base,hex,cell_goal(hex))' in wrapper and
   wrapper.index('write_cell(shadow,base,hex,cell_goal(hex))') < wrapper.index('{COST_ORIG("create_texture_2d:original");'), 'preserved goals applied to private initial buffer before native create')
ok('log_event("terrain_render_initial",initial_cells,0,0)' in wrapper, 'initial application count diagnostic')
# User/Claude 2026-10-29 local48: resetting a target must also reset its cliff profile.
# 2026-12-23 map1223-47: the cells stamp their boxes and the heights are worked out once at the end of the resync.
# The season ice flag reset (if(ice_flag[hex]>0){...}) now sits between the cliff reset and the CPU/queue refresh.
ok('goals[hex]=RestoreOriginal;has_goal[hex]=false;height_delta[hex]=0.0f;carve_delta[hex]=0.0f;cliff[hex]=false;if(ice_flag[hex]>0){ice_flag[hex]=0;--ice_count;}cpu_or_stamp_locked(hex);enqueue_around_locked(hex)' in native, 'full UI resync restores targets and cliff flags missing from new sidecar (2026-12-05: with the neighbours, natural edges)')
print(json.dumps({'terrain_render_r2b_source_checks': checks, 'failed': 0}))

cpu = native.split('static void cpu_cell_locked(unsigned hex) {', 1)[1].split('\nvoid heightfield_created', 1)[0]
gpu = native.split('static unsigned height_cell_locked(', 1)[1].split('#ifndef NO_RUNTIME_LOG', 1)[0]
ok('float height=height_at(x,z)' in cpu and 'shadow_height[at]=height_at(x,z)' in gpu,
   'CPU collision and GPU textures both evaluate production height_at')
ok('memset(cliff,0,sizeof(cliff))' in boundary and 'cliff[hex]=terrain==20 && original_terrain!=20' in native,
   'world boundaries clear cliff flags and native marks set or clear them')
ok('#ifndef NO_RUNTIME_LOG\nstatic void log_cliff_locked(unsigned hex) {' in native and
   'log_event("terrain_cliff",hex,static_cast<unsigned>(range),range>=150.0f?1:2)' in native,
   'cliff mark diagnostic is excluded from release')
print(json.dumps({'terrain_render_cliff_source_checks': checks, 'failed': 0}))

# User/Claude 2026-10-29 local55: requested dump, expanded fit and release proof.
ok('best_x-uv[2]' not in native and 'best_z-uv[3]' not in native and
   'log_event("water_mask_bound",bound>=0?1:0,selected?1:0,uv_bits[2])' in native, 'UV zw is diagnostic bits only')
# User/Claude 2026-10-29 local56: the mask carries per-terrain carve, so fit on inliers only.
ok('model<1' in native and 'dz=-8;dz<=8' in native and 'dx=-8;dx<=8' in native and
   'log_event("water_mask_fit2"' in native, 'nearest model searches full signed integer grid and reports errors')
ok('std::fabs(value-ground)<200' in native and 'if(e<200)errors.push_back(e);' in native and
   'inliers>=0.6f && median<=40.0f && tail<=200.0f' in native, 'carved water excluded from fit; inlier thresholds')
dump = native.split('#ifndef NO_RUNTIME_LOG\nstatic bool mask_dump_attempted;', 1)[1].split('\n#endif\nstatic void confirm_mask', 1)[0]
ok('CREATE_NEW' in dump and 'WriteFile(file,data.data(),bytes,&written,nullptr)' in dump and
   'mask_dump_attempted=true' in dump and 'L"water_mask"' in dump and 'L"ground_height"' in dump,
   'raw original dumps are diagnostic only, never overwrite and run once')
# local217 (user 2026-11-17 "덤프 끄기"): the 33 MB pair runs only with [diagnostics] water_diag=1.
ok('#elif defined(SAN14_WATER_DIAG_INCLUDED)\n    if(!water_diag::wanted())return;\n#else\n    return;\n#endif' in dump and
   dump.index('if(!water_diag::wanted())return;') < dump.index('write_mask_raw(directory,L"water_mask"'),
   'mask dump only behind the water_diag switch, before any file write')
ok('static void restore_mask_writes_locked' in native and 'water_diag is off by default' in native and
   'mask_selected=accepted?selected:-1;mask_ready=accepted>0;' in native and 'if(!mask_overflow)' in native and 'confirm_release_masks_locked(context);' in native,
   'every build selects the newest passing candidate and restores writes to a replaced one')
ok('m.original[at]+offset*mask_scale:m.original[at]' in native and
   'carve_change(m,static_cast<unsigned>(gx),static_cast<unsigned>(gz))' in native and 'static float original_carve_of(const WaterMask &m,size_t ground)' in native and   # te1222: the carve of the older rule or of a shape
   'old_carve_at(' in native and 'carve(terrain)-carve(original_terrain)' in native,   # local395: carve_at (the kernel, the shore profile near water made ground)
   'mask = original + ground offset + carve change; zero offset writes original bits')
print(json.dumps({'terrain_render_local55_source_checks': checks, 'failed': 0}))
ok(native.count('retain_pending_locked();clear_queue_locked()')==3 and native.count('clear_queue_locked();')==4, 'every dropped queue is remembered (map1223-38), except when all targets are cleared')
