import sys as _s14sys;_s14sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools'));from san14_paths import GAME,RUNTIME  # layout-sep 2026-12-11
import sys as _s, os as _o; _s.path.insert(0, _o.path.dirname(_o.path.abspath(__file__))); import ga_expand  # user 2026-11-05 patch resilience: sources spell addresses as GA(GA_x)
"""Read-only Steam identity, decoded/captured bytes, ABI, hook and catalog checks.
Steam .text is encrypted on disk; this explicitly distinguishes saved runtime
bytes from a fresh live-game verification. No game launch, live read or write.
"""
from pathlib import Path
import hashlib,json,re,struct,sys
P=Path(__file__).resolve().parents[1]
steam=(GAME/'SAN14CE_KO.exe').read_bytes()
decoded=(P/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe').read_bytes()
captured=(P/'build/ui_native_analysis/fixture/1a4a447d_text.bin').read_bytes()
def sections(data):
    pe=struct.unpack_from('<I',data,60)[0];table=pe+24+struct.unpack_from('<H',data,pe+20)[0]
    for i in range(struct.unpack_from('<H',data,pe+6)[0]):
        at=table+40*i
        yield data[at:at+8].rstrip(b'\0'),*struct.unpack_from('<IIII',data,at+8)
def read(at,n):
    for _,vs,va,rs,ro in sections(decoded):
        if va<=at and at+n<=va+rs:return decoded[ro+at-va:ro+at-va+n]
    raise KeyError(hex(at))
checks=0;fail=[]
def ok(value,why):
    global checks
    checks+=1
    if not value:fail.append(why)
def fnv(data):
    h=0xcbf29ce484222325
    for b in data:h=((h^b)*0x100000001b3)&0xffffffffffffffff
    return h
def code(at,hex_bytes,why):
    want=bytes.fromhex(hex_bytes)
    ok(read(at,len(want))==want and captured[at-0x1000:at-0x1000+len(want)]==want,why)
ok(hashlib.sha256(steam).hexdigest() in ('87ed4e46590e0939c9efcaef14fa0f892917604dfda86e0a4be319fccffa2d6a','782cf229a56cdde2b95399e0e7536740b3f5e96bea702679365e4dad061abdce'),'current Steam EXE identity')
ok(hashlib.sha256(decoded).hexdigest()=='1a4a447d14e68c40ad2a5107c29c7341c10eee8fc297a7b35032900c341dbcaa','decoded build identity')
ok(read(0x184D60,0x9A2)==captured[0x184D60-0x1000:0x184D60+0x9A2-0x1000],'complete decoded/captured function agreement through RET')
ok(fnv(read(0x184D60,0x9A2))==0x88d3021063886adb,'full function FNV fingerprint')
code(0x184D60,'488bc444894820','two complete nonrelative MOV instructions (7 bytes), leaf unwind')
code(0x184D67,'4c89401889501048894808','R8 goals, EDX start and RCX ctx saved')
code(0x184DA2,'48634d77488b7d6f','sixth arg clear bytes (RBP+77) and fifth arg node buffer (RBP+6F)')
code(0x1857E7,'41b901000000','caller passes goal_count in R9D')
code(0x1857ED,'896c2430','seventh arg flags at caller RSP+30')
code(0x1857F1,'498bcd','caller RCX context')
code(0x1857F4,'c744242810bd0000','sixth arg at caller RSP+28 (0xBD10 here)')
code(0x1857FC,'4c89442420','fifth arg buffer at caller RSP+20')
code(0x185801,'4c8d8424b0000000','R8 points to goal')
code(0x185810,'e84bf5ffff4885c0','E8 to 183A30 and RAX pointer/null consumed')
code(0x18581F,'488b4010','result parent pointer at +10')
# Scan the entire executable code section for relative CALL/JMP encodings. A
# cached instruction boundary independently confirms the sole E8 is executable.
relative={0xe8:[],0xe9:[]}
for name,vs,va,rs,ro in sections(decoded):
    if name!=b'.text':continue
    text=decoded[ro:ro+rs]
    for i in range(len(text)-4):
        op=text[i]
        if op in relative and va+i+5+struct.unpack_from('<i',text,i+1)[0]==0x184D60:relative[op].append(va+i)
ok(relative[0xe8]==[0x185810] and relative[0xe9]==[],'all .text direct CALL sites: one; tail JMP sites: zero')
calls=(P/'research/ghidra_full/1a4a447d14e68c40/calls.tsv').read_text(encoding='utf-8')
ok('\t00185810\t00184D60\tdirect' in calls,'ghidra export instruction boundary confirms direct caller')
absolute=struct.pack('<Q',0x140184D60)
ok(absolute not in decoded,'no embedded absolute function-address literal (does not prove absence of computed indirect calls)')
source=(P/'src/native_path_count.inl').read_text(encoding='utf-8')
core=(P/'src/path_count.h').read_text(encoding='utf-8')
for text,name in [(source,'module'),(core,'pure core')]:ok('#ifndef NO_RUNTIME_LOG' in text,name+' omitted in release')
ok(source.count('COST_SCOPE')==1 and 'COST_SCOPE' not in core,'one cost key (the search wrapper; main already carried it before the re-base)')
ok('static const unsigned entry=0x184D60,size=0x9A2;' in source and '0x88d3021063886adbull' in source,'runtime full-function guard constants')
ok('if(!guards_match()) {log_event("path_count_guard_rejected");return false;}' in source,'guard failure only skips diagnostic hook')
ok('!dev_group() || !diagnostic_logging || !mod_setting(L"diagnostics",L"path_count",0)' in source,'three runtime switch gates and default0')
ok('if(!root_ready)' in source and 'path_count_root_unavailable' in source,'fail closed without safe force boundary')
ok('RtlAddFunctionTable' in source and 'const unsigned char unwind[]={1,7,0,0}' in source,'copied leaf prologue registered with unwinder')
ok('original(ctx,start,goals,count,buffer,clear_bytes,flags)' in source and 'return output;' in source,'original seven-argument call and pointer return')
ok('thread_local path_count_core::Force force' in source and 'AcquireSRWLockExclusive(&day_lock)' in source,'force TLS and synchronized day totals')
ok('~' not in source,'no loader-lock TLS destructor logger')
progress=(P/'src/native_progress.inl').read_text(encoding='utf-8')
ok(progress.count('services::run_progress_flush();')==1 and progress.index('services::run_progress_flush();')>progress.index('__finally {progress_sample=previous;}'),'flush after original root return and TLS scope restoration')
# Refactor s54d (2026-12-15, docs/PACKAGE_RULES.md 1.7): the module lives in SAN14F_perf.dll; its flush joins the same service as a Host entry.
perf=(P/'src/package_perf.cpp').read_text(encoding='utf-8')
table=(P/'src/module_table_convenience.inl').read_text(encoding='utf-8')
ok('void __cdecl path_count_flush() {path_count::flush();}' in perf and '{sizeof(San14CoreTickV1),"path_count",10,nullptr,&path_count_flush}' in perf and
   'host->ext_add("path_count",SAN14_EXT_CORE_PROGRESS_FLUSH,san14_core_ext_version,&path_count_tick,sizeof(path_count_tick))<=0)return false;' in perf and
   '"progress_flush","path_count"' not in table and 'progress_flush.add("path_count"' not in table,'path_count joins the progress-flush service (W6-D)')
from hub_text import hub_text   # 2026-11-16 multi-unit refactor: hub = native_core.inl + native_patch_core.inl + native_adapter.cpp
adapter=hub_text(P)
import registry_text as R   # W5: includes come from the generated per-DLL lists
ok(R.unity().count('#include "native_path_count.inl"')==0 and R.hosts('native_path_count.inl')==[] and perf.count('#include "native_path_count.inl"')==1 and
   perf.index('#include "native_path_fast.inl"')<perf.index('#include "native_path_count.inl"'),'one include, in the package, after path_fast (its active flag)')
split=(P/'src/native_split_install.inl').read_text(encoding='utf-8')
# User/Claude 2026-10-25: path_fast and path_count share 183A30; successful fast install owns it.
import registry_text as R
# s54d: the two convenience values (force-AI profile, the calling thread's timed root) come through core.runtime, read at install and at every search.
ok('bool path_count_install() {\n    if(path_fast::active)log_event("path_count_skipped_path_fast");\n    else path_count::install(services::progress_profile_on(),[]() {return services::progress_scope_on();});\n    return true;\n}' in perf and
   '"path-count","path_count",&package_core::run<&path_count_install>' in perf and 'static void split_path_count_install()' not in split and
   'package_rows::install("path_count")' in R.row('path_count') and '!defined(NO_RUNTIME_LOG)' in R.cond('path_count'),'diagnostic install preserves root TLS identity and skips occupied 183A30')
ok('static bool __cdecl progress_profile() {return progress_native_active && progress_native_profile;}' in split and
   'static bool __cdecl progress_scope() {return progress_sample!=nullptr;}' in split and 'r.progress_profile=&progress_profile;r.progress_scope=&progress_scope;' in split,
   'core.runtime lends the same profile flag and thread root the convenience install passed')
# 2026-11-16: the three catalogs are generated from development/installer_map.json (v15.9+); the note text was rewritten there
# (용도/필요/주의 form), so label and note come from that row. Group, section, key and default 0 stay exact.
row=next(r for r in json.loads((P/'development/installer_map.json').read_text(encoding='utf-8-sig'))['items'] if r['key']=='path_count')
ok(row['group']=='diagnostics' and row['section']=='diagnostics' and row['default']==0 and not row['retired'],'catalog source row: diagnostics, default0')
label=row['label'];notes=row['note'].split('\n')
for name in ['installer/InstallerGui.cs','distribution/FeatureSelect.ps1','FeatureSelect.ps1']:
    text=(P/name).read_text(encoding='utf-8-sig');lines=[s for s in text.splitlines() if ('"path_count"' if name.endswith('.cs') else "Key='path_count'") in s]
    ok(len(lines)==1 and label in lines[0] and all(n in lines[0] for n in notes) and ('"기타(개발용)", "diagnostics", "diagnostics", "path_count", 0' in lines[0] if name.endswith('.cs') else "Group='diagnostics'; Section='diagnostics'; Key='path_count'; Default=0" in lines[0]),name+' catalog exact label, note, group, default')
ok(json.loads((P/'development/features.json').read_text(encoding='utf-8-sig'))['modules']['path-count']['tests']==['path-count'],'focused check route registered')
print(json.dumps(dict(status='path_count_static_verified' if not fail else 'failed',checks=checks,failures=fail,direct_call_sites=[hex(x) for x in relative[0xe8]],tail_jump_sites=relative[0xe9],steam_text_encrypted=True,gameplay_verified=False),ensure_ascii=False))
sys.exit(bool(fail))
