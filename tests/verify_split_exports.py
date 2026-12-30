"""Check actual release export ownership and pure loader contents without loading the game."""
from pathlib import Path
import hashlib,json,struct,sys
p=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(p/'tools'))
from pe_image import PEImage   # tracked copy (2026-11-16); was the untracked legacy audit_native_game
binary=p/'build/development/loader_split'
def exports(path):
    pe=PEImage(path);optional=struct.unpack_from('<I',pe.data,0x3c)[0]+24
    rva=struct.unpack_from('<I',pe.data,optional+112)[0]
    header=pe.read(rva,40);count,names=struct.unpack_from('<II',header,24)[0],struct.unpack_from('<I',header,32)[0]
    result=[]
    for i in range(count):
        address=struct.unpack('<I',pe.read(names+i*4,4))[0]
        result.append(pe.read(address,80).split(b'\0')[0].decode('ascii'))
    return sorted(result)
# s70 (refactor stage 3): only the loader's entries. What our DLLs give each other goes through SAN14_Host.dll (src/service_contracts.h).
expected={'dinput8.dll':['DirectInput8Create'],'SAN14_CombatAI.dll':['AIInitialize','SAN14CombatGetApi'],
          'SAN14_Convenience.dll':['AIInitialize','SAN14ConvenienceInitialize'],'SAN14_CCZ.dll':['SAN14CczGetApi'],
          # User exception 2026-11-05: the fifth DLL. Release Layout exports exactly the API entry, initialize and publish.
          'SAN14_Layout.dll':['SAN14LayoutGetApi','SAN14LayoutInitialize','SAN14LayoutPublish'],
          # 2026-11-24 user: the seventh DLL (2P / network play state), loaded by the convenience module.
          'SAN14_Multiplay.dll':['SAN14MultiplayGetApi'],
          'SAN14_ScenarioEditor.dll':['SAN14EditorAlone','SAN14EditorInitialize'],
          # 2026-12-12: SAN14_Host.dll, the service broker between our DLLs (no hooks), loaded by dinput8 right after Layout.
          'SAN14_Host.dll':['SAN14HostGetApi','SAN14HostInitialize']}
# 리팩토링 2단계 (2026-12-14, docs/PACKAGE_RULES.md 1.6): a feature package SAN14F_<id>.dll (src/package_<id>.cpp) exports one function.
expected.update({'SAN14F_%s.dll'%f.stem[len('package_'):]:['SAN14FeatureDescribe'] for f in sorted((p/'src').glob('package_*.cpp'))})
checks=0
for name,names in expected.items():
    assert exports(binary/name)==names,(name,exports(binary/name));checks+=1
loader=(binary/'dinput8.dll').read_bytes()
for marker in [b'split_modules_installed',b'campaign_v7',b'injury_protection_hooks_installed',b'award_warehouse_hooks_installed']:
    assert marker not in loader;checks+=1
assert len(loader)<(binary/'SAN14_Convenience.dll').stat().st_size;checks+=1
record=dict(status='split_binary_fixture_passed',checks=checks,exports=expected,loader_only=True,
            files={name:hashlib.sha256((binary/name).read_bytes()).hexdigest() for name in expected},gameplay_verified=False)
(p/'build/split_binary_fixture.json').write_text(json.dumps(record,indent=2)+'\n',encoding='utf-8')
print(json.dumps(record))
