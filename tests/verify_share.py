"""Run the packaged CMD/Windows PowerShell installers in isolated game folders."""
import sys as _s14sys;_s14sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools'));from san14_paths import GAME as _S14_GAME  # layout-sep 2026-12-11
from pathlib import Path
import concurrent.futures,hashlib,json,shutil,subprocess,tempfile,threading,zipfile
import configparser

PROJECT=Path(__file__).resolve().parents[1]
GAME=_S14_GAME
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest() if path.exists() else None
baseline={p.name:sha(p) for p in [GAME/'SAN14CE_KO.exe',GAME/'dinput8.dll',GAME/'SAN14_CombatAI.dll',GAME/'SAN14_Convenience.dll',GAME/'D3D11.dll']}
import sys
REPORT=Path(sys.argv[1]) if len(sys.argv)>1 else PROJECT/'build/share_package.json'
SHARE=json.loads(REPORT.read_text(encoding='utf-8'))
package=Path(SHARE['zip']).resolve()
package_root=PROJECT/'build/local_candidates' if SHARE.get('local_diagnostic_only') else PROJECT/'dist'
assert package.is_relative_to(package_root.resolve()) and package.suffix=='.zip'
fixture=Path(tempfile.mkdtemp(prefix='share_verify_',dir=PROJECT/'build')).resolve()
assert fixture.is_relative_to((PROJECT/'build').resolve()) and fixture.name.startswith('share_verify_')
checks=0;checks_lock=threading.Lock()
def check(value,label):
    global checks
    assert value,label
    with checks_lock:checks+=1
def invoke(game,mode,success=True):
    # v15.10: the installer calls the same manager; packages contain no CMD launchers.
    run=subprocess.run(['powershell.exe','-NoProfile','-ExecutionPolicy','Bypass','-File',str(game/'AI_TacticsMod/관리.ps1'),mode,'-NonInteractive'],cwd=game,capture_output=True,timeout=120)
    check((run.returncode==0)==success,run.stdout.decode('utf-8',errors='replace')+run.stderr.decode('utf-8',errors='replace'))
def saved_copy(game,name,data):   # a changed file of ours goes to AI_TacticsMod\\backup\\split_* before it is replaced or removed
    return any(q.read_bytes()==data for q in (game/'AI_TacticsMod/backup').glob('split_*/'+name))
try:
    def case(index,provider):   # each case has its own game folder
        game=fixture/str(index);game.mkdir()
        with zipfile.ZipFile(package) as archive:
            for name in archive.namelist():
                dest=(game/name).resolve();assert dest.is_relative_to(game.resolve())
                dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(archive.read(name))
        shutil.copyfile(GAME/'SAN14CE_KO.exe',game/'SAN14CE_KO.exe')
        packaged_manifest=json.loads((game/'AI_TacticsMod/build/input_package/manifest.json').read_text(encoding='utf-8'))
        if packaged_manifest.get('progress_log') and not (isinstance(packaged_manifest['progress_log'],dict) and packaged_manifest['progress_log'].get('runtime_logging_compiled_out')):
            ini=configparser.ConfigParser();ini.read(game/'AI_TacticsMod/diagnostics.ini',encoding='utf-8')
            check(ini.getint('diagnostics','enabled')==0,'shared diagnostics default off')
            ini.read(game/'AI_TacticsMod/progress_native.ini',encoding='utf-8')
            check(ini.getint('progress_native','profile')==0,'shared phase instrumentation default off')
        if packaged_manifest.get('target_retreat'):
            ini=configparser.ConfigParser();ini.read(game/'AI_TacticsMod/target_retreat.ini',encoding='utf-8')
            check(ini.getint('target_retreat','enabled')==1,'target-retreat fix enabled in shared package')
        if packaged_manifest.get('region_officers'):
            check(not packaged_manifest['region_officers'].get('one_shot_profile'),'regional profiler absent from manifest')
            check(not (game/'AI_TacticsMod/region_officers_profile.ini').exists(),'regional profiler config absent from package')
            regional_binary=(game/'AI_TacticsMod/build/input_package/SAN14_Convenience.dll').read_bytes()
            markers=['region_officers_profile.ini','region_officers_once.json','warm_adapter_cpu_us','trait_native_reads']
            check(all(marker.encode(encoding) not in regional_binary for marker in markers for encoding in ('ascii','utf-16le')),'regional profiler writer and counters absent from DLL')
        if packaged_manifest.get('gui_installer') and SHARE.get('gui_installer_included',True):
            gui=game/packaged_manifest['gui_installer']['file']
            check(gui.exists() and sha(gui)==packaged_manifest['gui_installer']['sha256'],'GUI installer EXE at root matches manifest')
        target=game/'dinput8.dll';chain=game/'SAN14_AI_PreviousInput.dll'
        state=game/'AI_TacticsMod/backup/input_state.json'
        payload=game/'AI_TacticsMod/build/input_package/dinput8.dll'
        new=payload.read_bytes();new_hash=sha(payload)
        split=packaged_manifest.get('split_modules')
        combat=game/'SAN14_CombatAI.dll';combat_payload=game/'AI_TacticsMod/build/input_package/SAN14_CombatAI.dll'
        combat_bytes=combat_payload.read_bytes() if split else None
        combat_hash=sha(combat_payload) if split else None
        ccz=game/'SAN14_CCZ.dll';ccz_payload=game/'AI_TacticsMod/build/input_package/SAN14_CCZ.dll'
        ccz_bytes=ccz_payload.read_bytes() if split and 'SAN14_CCZ.dll' in split.get('files',{}) else None
        ccz_hash=sha(ccz_payload) if ccz_bytes is not None else None
        previous_hash=hashlib.sha256(provider).hexdigest() if provider is not None else None
        if provider is not None:target.write_bytes(provider)
        for name,digest in packaged_manifest.get('asset_originals',{}).items():
            source=GAME/name
            if sha(source)!=digest:
                local_state=json.loads((PROJECT/'backup/input_state.json').read_text(encoding='utf-8-sig'))
                original=local_state.get('asset_restore',{}).get(name,{})
                check(original.get('sha256')==digest,'recorded original asset matches package')
                source=Path(original['backup']).resolve()
                check(source.is_relative_to((PROJECT/'backup').resolve()) and sha(source)==digest,'verified original asset backup')
            dest=game/name;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(source,dest)
            check(sha(dest)==digest,'layout fixture starts with original index')
        invoke(game,'Restore');check(sha(target)==previous_hash,'fresh restore leaves input unchanged')
        optional=[n for n in packaged_manifest.get('assets',{}) if n.endswith('.txt')]
        if index==1:
            # Reported case: a same-named reference text from another mod/older copy must not block a fresh install.
            for name in optional:(game/name).write_bytes(b'other mod text')
        invoke(game,'Apply');check(sha(target)==new_hash and sha(chain)==previous_hash,'initial apply and provider preservation')
        if ccz_bytes is not None:
            check(sha(ccz)==ccz_hash,'CCZ DLL installed separately')
            if packaged_manifest['release_version']=='v15.1':
                proof=json.loads((PROJECT/'build/v15_1_installation.json').read_text(encoding='utf-8'))
                local14=Path(proof['stage_backup'])/'files/SAN14_CCZ.dll'
                check(sha(local14)=='553ae296eabe73cc911cb79de0bf9bf11e594dbb4f2a63515ca8e8eb5fecb937','known local14 migration input hash')
                saved=json.loads(state.read_text(encoding='utf-8'));saved['release_version']='v15'
                saved['modules']['SAN14_CCZ.dll']='6482ac9e978cb09509a5f1b1b7081afe670ec81abd45eea7fd4ef020063e9484'
                state.write_text(json.dumps(saved),encoding='utf-8');ccz.write_bytes(local14.read_bytes())
                invoke(game,'Apply');check(sha(ccz)==ccz_hash and json.loads(state.read_text(encoding='utf-8'))['release_version']=='v15.1',
                    'known manual local14 CCZ upgrades to v15.1 through guarded manager')
        if index==1:
            for name in optional:
                owned=json.loads((game/'AI_TacticsMod/backup/input_state.json').read_text(encoding='utf-8'))['modules']
                check((game/name).read_bytes()==b'other mod text' and name not in owned,'existing reference text kept and not owned')
                (game/name).unlink()
            invoke(game,'Apply');check(all(sha(game/n)==packaged_manifest['assets'][n] for n in optional),'missing reference text installed on the next apply')
        for name,digest in packaged_manifest.get('assets',{}).items():
            asset=game/name;asset_payload=game/'AI_TacticsMod/build/input_package'/name
            data=asset_payload.read_bytes();check(sha(asset)==digest,'hover text installed')
            if name.endswith('.txt'):
                # Optional reference text: an edited copy is kept and released from ownership, never blocking.
                asset.write_bytes(b'foreign text');invoke(game,'Apply')
                check(asset.read_bytes()==b'foreign text','changed reference text preserved without blocking')
                asset.unlink();invoke(game,'Apply');check(sha(asset)==digest,'reference text reinstalled when absent')
            else:
                asset.write_bytes(b'foreign text');invoke(game,'Apply',False);invoke(game,'Restore',False)
                check(asset.read_bytes()==b'foreign text','changed hover text preserved');asset.write_bytes(data)
            asset_payload.write_bytes(b'bad text');invoke(game,'Apply',False)
            check(sha(asset)==digest,'bad hover text payload preserves installation');asset_payload.write_bytes(data)
        if split:
            check(sha(combat)==combat_hash,'both DLLs installed')
            # v18.1 (docs/V18_1_FIX.md 1): a missing or changed module of ours no longer stops an update or a removal; it is repaired.
            def repaired(path,digest):
                path.unlink();invoke(game,'Apply')
                check(sha(path)==digest and sha(target)==new_hash and sha(chain)==previous_hash,path.name+': a missing module is put back')
                path.write_bytes(b'changed '+path.name.encode());invoke(game,'Apply')
                check(sha(path)==digest and sha(target)==new_hash and saved_copy(game,path.name,b'changed '+path.name.encode()),path.name+': a changed module is backed up and replaced')
            repaired(combat,combat_hash)
            combat.write_bytes(b'changed before removal');invoke(game,'Restore')
            check(not combat.exists() and sha(target)==previous_hash and saved_copy(game,combat.name,b'changed before removal'),'removal backs up a changed module first')
            invoke(game,'Apply');check(sha(combat)==combat_hash and sha(target)==new_hash and sha(chain)==previous_hash,'apply after that removal')
            combat_payload.write_bytes(b'bad combat payload');invoke(game,'Apply',False)
            check(sha(target)==new_hash and sha(combat)==combat_hash,'bad combat payload leaves installed pair intact');combat_payload.write_bytes(combat_bytes)
            if split.get('loader_only'):
                convenience=game/'SAN14_Convenience.dll';convenience_payload=game/'AI_TacticsMod/build/input_package/SAN14_Convenience.dll'
                convenience_bytes=convenience_payload.read_bytes();convenience_hash=sha(convenience_payload)
                check(sha(convenience)==convenience_hash,'convenience DLL installed separately')
                repaired(convenience,convenience_hash);check(sha(combat)==combat_hash,'repairing convenience leaves the other modules intact')
                convenience_payload.write_bytes(b'bad convenience payload');invoke(game,'Apply',False)
                check(sha(convenience)==convenience_hash,'bad convenience payload preserves installed module');convenience_payload.write_bytes(convenience_bytes)
        invoke(game,'Apply');check(sha(target)==new_hash and sha(chain)==previous_hash,'repeat apply cannot chain itself')
        if not packaged_manifest.get('assets'):
            # Upgrade from pre-cleanup packages with an owned, edited or missing
            # optional text. It must leave DLL checks intact and release ownership.
            retired=game/'SAN14_전법설명.txt'
            for contents in (b'old owned text',b'user edited text',None):
                saved=json.loads(state.read_text(encoding='utf-8'))
                saved['modules'][retired.name]=hashlib.sha256(b'old owned text').hexdigest()
                state.write_text(json.dumps(saved),encoding='utf-8')
                if contents is None:
                    retired.unlink(missing_ok=True)
                else:retired.write_bytes(contents)
                invoke(game,'Apply')
                migrated=json.loads(state.read_text(encoding='utf-8'))
                check(retired.name not in migrated['modules'],'retired text ownership released')
                check((retired.read_bytes() if retired.exists() else None)==contents,'retired text left untouched')
            check(not (game/'AI_TacticsMod/build/input_package'/retired.name).exists(),'retired text absent from package')
        target.write_bytes(b'external change')
        # v18.1: another mod's dinput8.dll written over our loader. Apply chains it; removal gives it back.
        invoke(game,'Apply');check(sha(target)==new_hash and chain.read_bytes()==b'external change','another input DLL is chained, not lost')
        invoke(game,'Restore');check(target.read_bytes()==b'external change' and not chain.exists(),'removal gives the other input DLL back')
        invoke(game,'Apply');target.write_bytes(b'external change 2');invoke(game,'Restore')
        check(target.read_bytes()==b'external change 2' and not chain.exists(),'removal leaves another input DLL where it is')
        if provider is None:target.unlink()
        else:target.write_bytes(provider)
        invoke(game,'Apply');check(sha(target)==new_hash and sha(chain)==previous_hash,'back to the first installation');payload.write_bytes(b'corrupt payload')
        invoke(game,'Apply',False);check(sha(target)==new_hash,'payload failure leaves installed mod intact');payload.write_bytes(new)
        invoke(game,'Restore');check(sha(target)==previous_hash and not chain.exists(),'restore original provider or absence')
        for name in packaged_manifest.get('assets',{}):
            original=packaged_manifest.get('asset_originals',{}).get(name)
            check(sha(game/name)==original,'restore original asset or remove new asset')
        if split:check(not combat.exists(),'restore removes owned combat module')
        if split and split.get('loader_only'):check(not convenience.exists(),'restore removes owned convenience module')
        check(not json.loads(state.read_text(encoding='utf-8'))['installed'],'restore state recorded')
        invoke(game,'Restore');invoke(game,'Apply')
        # Existing local installation state uses the same schema: exercise update.
        old='SAN14_AI_PreviousInput.dll'.encode('utf-16-le')+b' fixture previous AI version';target.write_bytes(old)   # v18.1: our loader is known by this name inside it
        saved=json.loads(state.read_text(encoding='utf-8'));saved['installed_sha256']=hashlib.sha256(old).hexdigest()
        state.write_text(json.dumps(saved),encoding='utf-8')
        invoke(game,'Apply');check(sha(target)==new_hash and sha(chain)==previous_hash,'previous AI update preserves original provider')
        invoke(game,'Restore');check(sha(target)==previous_hash,'updated version can restore')
        if split and split.get('loader_only'):
            # Upgrade the actual previous two-DLL schema without retaining its base DLL as a provider.
            target.write_bytes(old);combat.write_bytes(combat_bytes)
            saved={'installed':True,'installed_sha256':hashlib.sha256(old).hexdigest(),'previous_sha256':previous_hash,'modules':{'SAN14_CombatAI.dll':combat_hash}}
            state.write_text(json.dumps(saved),encoding='utf-8')
            if provider is not None:chain.write_bytes(provider)
            invoke(game,'Apply');check(sha(target)==new_hash and sha(convenience)==convenience_hash and sha(chain)==previous_hash,'two-DLL to loader plus two feature DLLs upgrade')
            invoke(game,'Restore');check(sha(target)==previous_hash and not combat.exists() and not convenience.exists(),'upgraded three-DLL release restores original state')
        state.unlink();target.write_bytes(new)
        invoke(game,'Apply');check(not chain.exists() and sha(target)==new_hash,'our loader without a record is not chained into itself')
        invoke(game,'Restore');check(not target.exists() and not chain.exists(),'nothing is left after that removal')
        chain.write_bytes(b'existing reserved name')
        invoke(game,'Apply');check(sha(target)==new_hash and chain.read_bytes()==b'existing reserved name','a kept previous DLL stays chained')
        invoke(game,'Restore');check(target.read_bytes()==b'existing reserved name' and not chain.exists(),'removal puts it back as the input DLL');target.unlink()
        (game/'SAN14CE_KO.exe').write_bytes(b'unsupported exe')
        invoke(game,'Apply',False);check(not target.exists(),'unsupported executable receives no mod')
    with concurrent.futures.ThreadPoolExecutor(2) as pool:   # 2026-12-17: the two cases run at the same time
        for done in [pool.submit(case,index,provider) for index,provider in enumerate([None,b'fixture original input provider'])]:done.result()
    check(all(sha(GAME/name)==digest for name,digest in baseline.items()),'actual local installation unchanged')
    report={'status':'share_windows_launchers_verified','checks':checks,'python_required_by_recipient':False,
            'existing_provider_and_no_provider_tested':True,'actual_local_installation_unchanged':True,
            'zip_sha256':sha(package),'candidate_gameplay_verified':False}
    (PROJECT/('build/share_verification.json' if REPORT.name=='share_package.json' else 'build/share_verification_'+REPORT.stem.split('share_package_')[-1]+'.json')).write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(report,indent=2))
finally:
    # Only remove this freshly created fixture, after checking its absolute scope.
    assert fixture.is_relative_to((PROJECT/'build').resolve()) and fixture.name.startswith('share_verify_')
    shutil.rmtree(fixture)
