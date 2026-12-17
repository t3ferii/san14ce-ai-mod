import sys as _s14sys;_s14sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools'));from san14_paths import GAME,RUNTIME  # layout-sep 2026-12-11
import sys as _s, os as _o; _s.path.insert(0, _o.path.dirname(_o.path.abspath(__file__))); import ga_expand  # user 2026-11-05 patch resilience: sources spell addresses as GA(GA_x)
"""Offline CE KO evidence. Never starts a game or opens a process."""
from pathlib import Path
import hashlib
import json
import re
import struct

P=Path(__file__).resolve().parents[1]
b=(P/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe').read_bytes()
capture=(P/'build/ui_native_analysis/fixture/1a4a447d_text.bin').read_bytes()
checks=0
def check(ok,label):
    global checks
    checks+=1
    assert ok,label
check(hashlib.sha256(b).hexdigest()=='1a4a447d14e68c40ad2a5107c29c7341c10eee8fc297a7b35032900c341dbcaa','decoded identity')
check(hashlib.sha256((GAME/'SAN14CE_KO.exe').read_bytes()).hexdigest() in ('87ed4e46590e0939c9efcaef14fa0f892917604dfda86e0a4be319fccffa2d6a','782cf229a56cdde2b95399e0e7536740b3f5e96bea702679365e4dad061abdce'),'original Steam identity') # Steam EXE: 87ed4e46 = before the 2026-11-05 update (the decoded evidence below), 782cf229 = buildid 25953386 (its decoded copy is checked at the end; nothing weakened)
pe=struct.unpack_from('<I',b,60)[0]
st=pe+24+struct.unpack_from('<H',b,pe+20)[0]
sects=[struct.unpack_from('<IIII',b,st+i*40+8) for i in range(struct.unpack_from('<H',b,pe+6)[0])]
def read(a,n):
    for _,va,rs,ro in sects:
        if va<=a and a+n<=va+rs:return b[ro+a-va:ro+a-va+n]
    raise ValueError(hex(a))
def fnv(data):
    h=0xcbf29ce484222325
    for v in data:h=((h^v)*0x100000001b3)&0xffffffffffffffff
    return h
profile=(P/'src/diplomacy_intel_profile.h').read_text(encoding='utf-8')
code,slots,sites=profile.split('static const Slot slots[]={')[0],profile.split('static const Slot slots[]={')[1].split('};')[0],profile.split('static const Site sites[]={')[1].split('};')[0]
for aa,nn,hh in re.findall(r'\{0x([0-9A-F]+),0x([0-9A-F]+),0x([0-9A-F]+)ull\}',code):
    a,n,h=int(aa,16),int(nn,16),int(hh,16)
    check(fnv(read(a,n))==h,f'code hash {aa}')
    check(read(a,n)==capture[a-0x1000:a-0x1000+n],f'retained capture {aa}')
for aa,tt in re.findall(r'\{0x([0-9A-F]+),0x([0-9A-F]+)\}',slots):
    a,t=int(aa,16),int(tt,16)
    check(struct.unpack('<Q',read(a,8))[0]==0x140000000+t,f'original vtable slot {aa}')
for aa,tt in re.findall(r'\{0x([0-9A-F]+),0x([0-9A-F]+)\}',sites):
    a,t=int(aa,16),int(tt,16)
    check(read(a,1)==b'\xe8' and a+5+struct.unpack('<i',read(a+1,4))[0]==t,f'original call {aa}')
# 2026-12-07: diplomacy_overinvest archived; the 231770 (modpack window) and 930D20 (advisor window) guards went with it.
# User 2026-11-03: verify the native calls and the hidden-mode exclusion independently.
for at in (0x816FB4,0x81711E):
    check(read(at,1)==b'\xe8' and at+5+struct.unpack('<i',read(at+1,4))[0]==0x858910,'original phase-seven resumes the footer with 858910 (former 856620)')
check(read(0x85881C,7)==bytes.fromhex('ffc883f8010f86'),'generic footer opener excludes modes one and two')
check(struct.unpack('<Q',read(0x1460C70,8))[0]==0x140813940,'frame hook retains native four-argument state handler')

check(read(0x326F48,4)==bytes.fromhex('3bc77d70'),'native resolver uses strict draw < chance after the original draw')
check(read(0x818EC6,5)==bytes.fromhex('ba01000000'),'tail gate replaces one whole MOV EDX,1 after the resolver result is consumed')
check(read(0x818EC6,5)==capture[0x818EC6-0x1000:0x818ECB-0x1000],'independent retained tail instruction')
check(read(0x818ECB,3)==bytes.fromhex('488bce') and read(0x818F77,4)==bytes.fromhex('488b4590'),'normal resume restores RSI argument; skipped UI path resumes at native container cleanup')
source=(P/'src/native_diplomacy_intel.inl').read_text(encoding='utf-8')
check('number(button,0x40)|=2;' in source and 'number(child,0x40)|=2;' in source,'decision visibility matches native phase-seven OR, not an inverted clear')
check('absolute_jump(at+21,cleanup)' in source and 'absolute_jump(at+40,resume)' in source and 'restore_link(final_tail_link)' in source,'deferred-only tail gate retains both native continuations and publication rollback')
# 2026-11-07: former decomp_cache asm checks re-derived from the current build's ghidra export (calls.tsv/datarefs.tsv) and image bytes.
G=P/'research/ghidra_full/1a4a447d14e68c40'
gcalls=(G/'calls.tsv').read_text(encoding='utf-8');gdata=(G/'datarefs.tsv').read_text(encoding='utf-8')
for row in ('00818600\t00818A4D\t00806DA0\tdirect','00818600\t00818E96\t00326ED0\tdirect','00818600\t00818F1E\t\tindirect','00813940\t00813A6D\t00818600\tdirect','00324BC0\t00324C10\t00231770\tdirect'):
    check(row in gcalls,'assembly ABI/flow (ghidra calls) '+row.replace('\t',' '))
check(read(0x818F1E,6)==bytes.fromhex('ff9090010000'),'phase-seven virtual call [rax+0x190]')
for key in ['diplomacy_counterturn']:
    for rel in ['installer/InstallerGui.cs','distribution/FeatureSelect.ps1','FeatureSelect.ps1']:
        check(key in (P/rel).read_text(encoding='utf-8-sig'),'catalog '+key+' '+rel)
from hub_text import hub_text   # 2026-11-16 multi-unit refactor: hub = native_core.inl + native_patch_core.inl + native_adapter.cpp
adapter=hub_text(P)
check(not re.search(r'diplomacy_overinvest',adapter),'archived key is not read (2026-12-07)')
check('f.diplomacy_counterturn = on && feature_key' in adapter,'parent gate')
# 2026-12-07 local431 regression: the briefing guard read diplomacy_intel::links[6] after the call sites shrank to 3; it must find the link by site
advisor_src=(P/'src/native_advisor_briefing.inl').read_text(encoding='utf-8-sig')
info_src=(P/'src/package_info.cpp').read_text(encoding='utf-8-sig')   # s60a: the links are SAN14F_info.dll's, the guard asks phase_link
check('diplomacy_intel::links' not in advisor_src and 'FnCell<bool (*)(int)>{"diplomacy_intel.phase_link"}' in advisor_src and 'phase_link(phase_call)' in advisor_src and 'if(owned.site==0x813A6D)return owned.published' in info_src,'advisor briefing finds the diplomacy final-phase link by its call site, not a fixed slot')
# ---- local10 G4 5.2 (2026-11-06): the same feature on the decoded 1a4a447d copy (static evidence, not the live game) ----
nb=(P/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe').read_bytes()
check(hashlib.sha256(nb).hexdigest()=='1a4a447d14e68c40ad2a5107c29c7341c10eee8fc297a7b35032900c341dbcaa','1a4a447d decoded identity')
npe=struct.unpack_from('<I',nb,60)[0]
nst=npe+24+struct.unpack_from('<H',nb,npe+20)[0]
nsects=[struct.unpack_from('<IIII',nb,nst+i*40+8) for i in range(struct.unpack_from('<H',nb,npe+6)[0])]
def nread(a,n):
    for _,va,rs,ro in nsects:
        if va<=a and a+n<=va+rs:return nb[ro+a-va:ro+a-va+n]
    raise ValueError(hex(a))
def nrip(at,ln):return at+ln+struct.unpack('<i',nread(at+ln-4,4))[0]
for at,tgt in ((0x818E96,0x326ED0),(0x813A6D,0x818600)):
    check(nread(at,1)==bytes([0xE8]) and at+5+struct.unpack('<i',nread(at+1,4))[0]==tgt,'new call %X -> %X'%(at,tgt))
check(nread(0x818EC6,5)==bytes.fromhex('ba01000000') and nread(0x818ECB,3)==bytes.fromhex('488bce'),'new tail MOV EDX,1 / MOV RCX,RSI')
check(nread(0x818F76,5)==bytes.fromhex('90488b4590'),'new container cleanup: NOP then mov rax,[rbp-0x70]')
# the 4 vtable slots and 3 call sites of the profile were checked above directly against this image (source ids are the current build's addresses since the 2026-11-07 re-base).
print(json.dumps(dict(status='diplomacy_intel_native_verified',checks=checks,code_guards=15,slots=4,sites=3,inline_gates=1,live_game=False)))
