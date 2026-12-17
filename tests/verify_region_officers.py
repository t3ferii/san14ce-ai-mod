import sys as _s14sys;_s14sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools'));from san14_paths import GAME,RUNTIME  # layout-sep 2026-12-11
import sys as _s, os as _o; _s.path.insert(0, _o.path.dirname(_o.path.abspath(__file__))); import ga_expand  # user 2026-11-05 patch resilience: sources spell addresses as GA(GA_x)
"""Current-file ABI checks; optional bounded PROCESS_VM_READ observation only."""
from pathlib import Path
import argparse, ctypes as C, hashlib, json, re, struct, sys
from ctypes import wintypes as W
P=Path(__file__).resolve().parents[1]; GAME=GAME
sys.path.insert(0,str(P/'research/ui_atlas'))
from build_catalog import PE
SOURCE=P/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe'   # decoded 1a4a447d image (build_catalog's own SOURCE is the former build)
EXPECTED='1a4a447d14e68c40ad2a5107c29c7341c10eee8fc297a7b35032900c341dbcaa'

def digest(data): return hashlib.sha256(data).hexdigest()

def verify_live(pid,pe,profile):
    sys.path.insert(0,str(P/'legacy/FogMod_Source/tools'))
    from audit_running_game import MODULEENTRY32W
    k=C.WinDLL('kernel32',use_last_error=True)
    k.CreateToolhelp32Snapshot.argtypes=[W.DWORD,W.DWORD];k.CreateToolhelp32Snapshot.restype=W.HANDLE
    k.Module32FirstW.argtypes=[W.HANDLE,C.POINTER(MODULEENTRY32W)];k.Module32FirstW.restype=W.BOOL
    k.Module32NextW.argtypes=k.Module32FirstW.argtypes;k.Module32NextW.restype=W.BOOL
    k.CloseHandle.argtypes=[W.HANDLE]
    k.OpenProcess.argtypes=[W.DWORD,W.BOOL,W.DWORD];k.OpenProcess.restype=W.HANDLE
    k.ReadProcessMemory.argtypes=[W.HANDLE,C.c_void_p,C.c_void_p,C.c_size_t,C.POINTER(C.c_size_t)];k.ReadProcessMemory.restype=W.BOOL
    snap=k.CreateToolhelp32Snapshot(0x18,pid);assert snap!=C.c_void_p(-1).value
    entry=MODULEENTRY32W();entry.dwSize=C.sizeof(entry)
    try:
        assert k.Module32FirstW(snap,C.byref(entry))
        while entry.szModule.lower()!='san14ce_ko.exe':
            assert k.Module32NextW(snap,C.byref(entry)),'Game module not found'
        assert Path(entry.szExePath).resolve()==(GAME/'SAN14CE_KO.exe').resolve()
        base=entry.modBaseAddr
    finally:k.CloseHandle(snap)
    handle=k.OpenProcess(0x410,False,pid);assert handle,'Read-only game access unavailable'
    def read(addr,n):
        b=C.create_string_buffer(n);count=C.c_size_t()
        assert k.ReadProcessMemory(handle,addr,b,n,C.byref(count)) and count.value==n,C.get_last_error()
        return b.raw
    try:
        for row in profile:
            assert read(base+row['rva'],row['size'])==pe.read(row['rva'],row['size']),hex(row['rva'])
        for slot,expected in [(0x139D378,0x1A9250),(0x139D390,0x1A87D0),(0x139D368,0x19C4A0),(0x139CA08,0x1A91A0),(0x139CA20,0x1A88A0),(0x139C9F8,0x19C620)]:
            assert struct.unpack('<Q',read(base+slot,8))[0]==base+expected,hex(slot)
        mode=struct.unpack('<I',read(base+0x214624C,4))[0]
        return dict(pid=pid,function_ranges=len(profile),original_slots=6,map_mode=mode,
                    access='PROCESS_VM_READ|PROCESS_QUERY_INFORMATION',memory_written=False,game_functions_invoked=False)
    finally:k.CloseHandle(handle)

def main():
    parser=argparse.ArgumentParser();parser.add_argument('--pid',type=int);args=parser.parse_args()
    pe=PE(SOURCE);assert digest(pe.data)==EXPECTED
    assert digest((GAME/'SAN14CE_KO.exe').read_bytes()) in ('87ed4e46590e0939c9efcaef14fa0f892917604dfda86e0a4be319fccffa2d6a','782cf229a56cdde2b95399e0e7536740b3f5e96bea702679365e4dad061abdce') # Steam EXE: 87ed4e46 = before the 2026-11-05 update, 782cf229 = buildid 25953386 (build table, nothing weakened)
    # 2026-11-07: the guarded function ranges come from the header itself (single source after the re-base); research/area_officer_overlay/profile.json
    # is the former build's artifact and is not read any more. Each row is re-hashed from the decoded image below.
    header=(P/'src/region_officer_profile.h').read_text()
    profile=[dict(rva=int(a,16),size=int(b,16),hash=int(c,16),sha256=digest(pe.read(int(a,16),int(b,16)))) for a,b,c in re.findall(r'\{0x([0-9A-F]+),0x([0-9A-F]+),0x([0-9A-F]+)ull\}',header)]
    assert len(profile)==48,len(profile)
    for row in profile:
        raw=pe.read(row['rva'],row['size']);assert digest(raw)==row['sha256']
        h=0xCBF29CE484222325
        for byte in raw:h=((h^byte)*0x100000001B3)&((1<<64)-1)
        assert h==row['hash']
        assert f'{{0x{row["rva"]:X},0x{row["size"]:X},0x{h:016X}ull}}' in header
    # Native CCapitalInfo data getter and area ownership, separately from fixtures.
    assert bytes.fromhex('488B89F0010000') in pe.read(0x19F440,32)
    assert pe.read(0x22E66C,5)==bytes.fromhex('0FB64114C3')
    # City label (CFootholdInfoLayout): +1F0 object +4E base id -> building +10 centre (22D500), tile +12 area (22A7B0).
    assert pe.read(0x22EF56,4)==bytes.fromhex('0FB7414E') and bytes.fromhex('98DA0600') in pe.read(0x22EF50,0x30)
    assert pe.read(0x1A4807,7)==bytes.fromhex('488D1D321AFA01')
    assert 0x1A4807+7+struct.unpack('<i',pe.read(0x1A480A,4))[0]==0x2146240
    for slot,rva in [(0x139D378,0x1A9250),(0x139D390,0x1A87D0),(0x139D368,0x19C4A0),(0x139CA08,0x1A91A0),(0x139CA20,0x1A88A0),(0x139C9F8,0x19C620)]:
        assert struct.unpack('<Q',pe.read(slot,8))[0]==pe.base+rva
    source='\n'.join((P/n).read_text(encoding='utf-8') for n in ['src/native_region_officers.inl','src/native_region_officer_traits.inl'])
    calls={int(x,16) for x in re.findall(r'\(0x([A-Fa-f0-9]+)\)\(',source)}
    assert not calls & {0x29DE10,0x27BF90,0x19AC20,0x19A270,0x36E80,0x7B0B0},'Domestic mutation/button route is forbidden'
    assert 'CDomesticAreaBtnBase' not in source.split('namespace region_officers',1)[1]
    assert pe.read(0x34371D,7)==bytes.fromhex('0FB681BA000000')
    assert pe.read(0x343725,7)==bytes.fromhex('0FB681B6000000')
    assert struct.unpack('<4I',pe.read(0x13B6AB0,16))==(33,34,36,37)
    assert struct.unpack('<Q',pe.read(0x1A2E830+38*96+24,8))[0]==pe.base+0x363AC0
    # v12.19: QPC only for the heavy-step cooldown (no timing output); still no writer.
    assert 'heavy_resume=end+2*(end-begin)' in source and 'if(heavy_clock()<heavy_resume)return false;' in source
    for removed in ('metrics::','observe_text','region_officers_once.json','region_officers_profile.ini','WriteFile','CreateFileW'):
        assert removed not in source,removed
    assert not (P/'src/native_region_officer_metrics.inl').exists()
    import registry_text as R   # W5: includes come from the generated list of the convenience root
    assert R.hosts('native_region_officers.inl')==['convenience']
    guard=R.unity('convenience').split('#include "native_region_officers.inl"',1)[0].rsplit('#if ',1)[1].split('\n',1)[0]
    assert guard=='defined(SPLIT_BASE) && !defined(SPLIT_MODULE_FIXTURE)'
    report=dict(status='region_officer_current_exe_passed',function_ranges=len(profile),original_slots=6,
                original_exe_unchanged=True,convenience_only=True,installed=False,gameplay_verified=False,fps_measured=False)
    if args.pid:report['live_byte_observation']=verify_live(args.pid,pe,profile)
    output=P/'build/development/region_officers';output.mkdir(parents=True,exist_ok=True)
    (output/('live-bytes.json' if args.pid else 'native-bytes.json')).write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(report,ensure_ascii=False))
if __name__=='__main__':main()
