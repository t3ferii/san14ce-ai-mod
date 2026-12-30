"""Stage a fresh unsigned, log-free release without touching the installed game."""
from pathlib import Path
import argparse
import hashlib
import json
import shutil
from install_local import sources
from install_damage_preview import exports

P=Path(__file__).resolve().parents[1]
def read(p):return json.loads(p.read_text(encoding='utf-8-sig'))
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def save(p,v):p.write_text(json.dumps(v,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')

def enrich_layout(layout):
    # The build machine gathers release history; runtime packages need no dev files.
    current={(int(r['ktid']),int(r['offset']),int(r['size'])) for r in layout['records']}
    hashes=set();records={}
    historical=[P/'build/public_v15_package/traits9_layout.json']
    historical += [P/f'build/public_v15_{n}_package/traits9_layout.json' for n in range(1,5)]
    historical += [P/'updates/v15.3/files/AI_TacticsMod/build/input_package/traits9_layout.json']
    for source in historical:
        if not source.is_file(): continue
        old=read(source)
        if old.get('bank_sha256'): hashes.add(old['bank_sha256'])
        for r in old.get('records',[]):
            key=(int(r['ktid']),int(r['offset']),int(r['size']))
            if key not in current: records[key]={'ktid':key[0],'offset':key[1],'size':key[2]}
    layout['legacy_bank_sha256']=sorted(hashes)
    layout['legacy_records']=[records[k] for k in sorted(records)]
    for r in layout['records']:
        try: locator=__import__('re').search(rb'([0-9a-f]+)@([0-9a-f]+)(?:#([0-9a-f]+))?\x00?$',__import__('base64').b64decode(r['original_entry']))
        except Exception: locator=None
        assert not locator or not (locator.group(3) and 24 <= int(locator.group(3),16) <= 31), 'original_entry points to mod bank 24..31: '+str(r['ktid'])

def check_index_entries(layout,bind,declared=None):
    """The declaration for other modders lists the index entries we redirect; it must match the banks that ship."""
    declared=declared or read(P/'development/index_entries.json')
    shipped={'0002/screenlayout.rdb':sorted(r['ktid'] for r in layout['records'])}
    for g in bind['indexes']:   # ships and troops are two parts of one index: both count
        k='0002/%s.rdb'%g['index'].lower();shipped[k]=sorted(set(shipped.get(k,[]))|{r['ktid'] for r in g['records']})
    assert shipped=={k:v for k,v in declared.items() if k!='_'},'development/index_entries.json differs from the shipped banks: update it, then run gen_module_manifests.py --apply'


def main():
    a=argparse.ArgumentParser()
    a.add_argument('version');a.add_argument('--layout',required=True)
    # 2026-12-17 (v18.6): the duel motion bind (tools/motion/duelbind.py). Required: without it the relay duel silently shows only the
    # motions every weapon set has.
    a.add_argument('--motion',default='build/duel_motion',help='folder with duel_motion.json and its banks')
    args=a.parse_args()
    assert args.version.replace('.','').replace('-','').isalnum()
    stage=P/'build'/('public_'+args.version.replace('.','_').replace('-','_')+'_package')
    assert not stage.exists(),'Existing stage is protected'
    # v18.5 (2026-12-17): the hire editor opened only in our diagnostic build, its open call stood in a log_event argument.
    __import__('subprocess').run([__import__('sys').executable,'-X','utf8',str(P/'tools/check_log_side_effects.py')],check=True)
    # user 2026-12-19: no token or key may leave this PC (repository files, then the built EXE).
    __import__('subprocess').run([__import__('sys').executable,'-X','utf8',str(P/'tools/check_secrets.py')],check=True)
    __import__('subprocess').run([__import__('sys').executable,'-X','utf8',str(P/'tools/check_secrets.py'),str(P/'build/development/installer/AI모드_설치관리자.exe')],check=True)
    binary=P/'build/development/loader_split'
    original=read(P/'build/input_package/manifest.json')
    m=read(P/'build/input_package/manifest.json')
    inputs=sources()
    newest=max((P/n).stat().st_mtime for n in inputs if n.startswith('src/'))
    expected={'dinput8.dll':['DirectInput8Create'],'SAN14_CombatAI.dll':['AIInitialize','SAN14CombatGetApi'],
              'SAN14_Convenience.dll':['AIInitialize','SAN14ConvenienceInitialize'],'SAN14_CCZ.dll':['SAN14CczGetApi'],
              # 2026-11-05 user exception: 5th DLL, loaded first by dinput8; without it the Layout-managed features stay off.
              'SAN14_Layout.dll':['SAN14LayoutGetApi','SAN14LayoutInitialize','SAN14LayoutPublish'],
              # 2026-12-04 user 「멀티플레이 180 탭 퇴역」: SAN14_ModPack.dll (4계절) and SAN14_Multiplay.dll (2P) are still built
              # (code kept for a later upgrade) but no longer shipped; their keys are retired and never read.
              'SAN14_ScenarioEditor.dll':['SAN14EditorAlone','SAN14EditorInitialize'],
              # 2026-12-12: service broker between our DLLs, loaded by dinput8 right after Layout.
              'SAN14_Host.dll':['SAN14HostGetApi','SAN14HostInitialize']}
    # 리팩토링 2단계 (2026-12-14): feature packages SAN14F_<id>.dll (src/package_<id>.cpp) export only SAN14FeatureDescribe.
    expected.update({'SAN14F_'+q.stem[len('package_'):]+'.dll':['SAN14FeatureDescribe'] for q in sorted((P/'src').glob('package_*.cpp'))})
    for n,e in expected.items():
        assert exports(binary/n)==e,n
        if n!='dinput8.dll':
            assert (binary/n).stat().st_mtime>=newest,'Stale release build: '+n
            b=(binary/n).read_bytes()
            assert b'day=' not in b and 'function_cost_'.encode('utf-16le') not in b,'Diagnostic binary: '+n
            # The scenario editor's watchers are diagnostic code too (its base / area extension itself is released since 2026-12-19, user
            # 「배포판 lock거는 코드 풀어」). Its event names stay in a public DLL, so the marks are those only a diagnostic build has.
            marks=(b'base_ext_compare',b'scenario_editor_watch',b'scenario_editor_audit',b'scenario_editor_integrity',b'scenario_editor_troops_most',b'scenario_editor_start_ms',b'scenario_editor_links_us',
                   b'scenario_editor_moved_state',b'scenario_editor_late_write',b'scenario_editor_effect_node',b'scenario_editor_gate_model',b'scenario_editor_model_taken',b'scenario_editor_base_state',b'scenario_editor_city_asks')
            found=[k.decode() for k in marks if k in b]
            assert not found,'Diagnostic code of the scenario editor in a public DLL: '+n+' '+', '.join(found)
            # ...and the extension has to be whole: the path search trusts the editor's entry patch (base_ext_site.h) in the same release.
            assert n!='SAN14_ScenarioEditor.dll' or b'scenario_editor_base_create' in b,'The public editor lost the base extension'
    layout=(P/args.layout).resolve()
    assert layout.is_relative_to(P.resolve())
    j=read(layout/'traits9_layout.json')
    assert sha(layout/'traits9_layout.bin')==j['bank_sha256']
    enrich_layout(j)
    old_layout=read(P/'build/input_package/traits9_layout.json')
    assert all(r in j['records'] for r in old_layout['records'])
    motion=(P/args.motion).resolve()
    bind=read(motion/'duel_motion.json')
    assert bind['format']==2 and all(sha(motion/g['file'])==g['bank_sha256'] for g in bind['indexes']),'Motion bank hash mismatch'
    check_index_entries(j,bind)
    stage.mkdir()
    for n in ['duel_motion.json']+[g['file'] for g in bind['indexes']]:shutil.copyfile(motion/n,stage/n)
    for n in expected:shutil.copyfile(binary/n,stage/n)
    gui='AI모드_설치관리자.exe'
    shutil.copyfile(P/'build/development/installer'/gui,stage/gui)
    shutil.copyfile(layout/'traits9_layout.bin',stage/'traits9_layout.bin')
    save(stage/'traits9_layout.json',j)
    # Installer update/rollback colours (user 2026-11-01): feature catalogue of every published release + this one.
    import subprocess,sys
    subprocess.run([sys.executable,'-B','-X','utf8',str(P/'tools/release_features.py'),args.version,str(stage/'release_features.json')],check=True)
    files={n:sha(stage/n) for n in expected}
    m.update(release_version=args.version,dll_sha256=files['dinput8.dll'],local_diagnostic_only=False,
             code_signed=False,gameplay_verified=False,progress_log={'runtime_logging_compiled_out':True,'enabled':False},
             function_cost_profile={'enabled':False,'compiled_out':True})
    m['split_modules'].update(files=files,source_sha256=inputs,source_sha256_by_module={n:inputs for n in expected},
        runtime_log_writers_compiled_out=True,gameplay_verified=False,startup_verified=False)
    m['gui_installer'].update(sha256=sha(stage/gui))
    # 2026-12-26 (ships1226-30): the unit pictures, the band portraits and 확대전장 are not in the package; the installer receives them from 자료실.
    import library_build;shutil.copyfile(library_build.fits(),stage/'library.json');m['library']={'file':'library.json','sha256':sha(stage/'library.json')};m.pop('ccz_assets',None)
    m['advisor_assets']={'assets/advisor/skins.bin':sha(P/'assets/advisor/skins.bin')}   # 2026-12-18 report window skins
    import scenario_packs;m['scenario_assets']=scenario_packs.shipped(('seungrii',))   # 2026-12-24 승리이 님의 시나리오
    # v15.17..2026-12-03: SAN14_ModPack.dll / season bake read the 4계절 data (data/season). 2026-12-04: the 4계절 keys are retired and
    # the DLL is not shipped, so the package carries no season data (the guarded Apply removes the old copy; GitHub keeps it).
    m.pop('season_assets',None)
    m['feature_switches']['count']=(P/'distribution/FeatureSelect.ps1').read_text(encoding='utf-8-sig').count('@{Group=')
    m['layout_patch'].update(bank_sha256=j['bank_sha256'],json_sha256=sha(stage/'traits9_layout.json'),merge=str(len(j['records']))+' ktid entries')
    m['progress_native']['profile_logging_compiled_out']=True
    m['expert_adjacency_presets']={'owner':'SAN14_Convenience.dll','layout':0xDA74DA9F,'nodes':[48],
        'create_during_native_row_init':True,'exclusive_per_force':True,'apply_on_standard':True,
        'decimal_percent_saved':True,'gameplay_verified':False,'screen_verified':False}
    save(stage/'manifest.json',m)
    report={'status':'public_release_staged','version':args.version,'installed_baseline':original['release_version'],
        'files':files,'layout_records':len(j['records']),'settings_count':m['feature_switches']['count'],
        'code_signed':False,'gameplay_verified':False,'stage':str(stage),'sources':inputs}
    save(P/'build'/('public_'+args.version.replace('.','_').replace('-','_')+'_preparation.json'),report)
    print(json.dumps({k:report[k] for k in ('status','version','stage','layout_records','settings_count')}))

if __name__=='__main__':main()
