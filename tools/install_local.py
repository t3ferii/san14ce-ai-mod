"""Shared guarded LOCAL install for every session (docs/SESSION_RULES.md). No shared ZIP release.

  python -B -X utf8 tools/install_local.py prepare <version> --modules loader,layout,combat,convenience,ccz [--gui] --note "<what>"
  python -B -X utf8 tools/install_local.py install <version>
  python -B -X utf8 tools/install_local.py switch-package <package folder> [--dry-run]

Only the listed modules are replaced from build/development/loader_split_diagnostic (build them first
with tools/build_split.ps1 -RuntimeDiagnostics); every other installed DLL is kept byte-for-byte.
--gui replaces the installer with build/development/installer (tools/build_installer.ps1).
--layout <folder> replaces the ScreenLayout bank (traits9_layout.bin/.json, a superset of the staged records).
--motion <folder> stages the duel motion bind (duel_motion.bin/.json, tools/motion/duelbind.py; SplitManage Get-MotionBindPlan).
Backup -> stage -> manifest -> guarded Apply (관리.ps1) -> verification; any failure restores the backup.
"""
from pathlib import Path
from datetime import datetime, timezone
import argparse, configparser, hashlib, json, os, re, shutil, stat, subprocess, uuid
from package_mod import atomic_write, no_game, ORIGINAL_SHA, KNOWN_ORIGINAL_SHAS
from install_damage_preview import exports, windows_script

P=Path(__file__).resolve().parents[1]
# layout-sep 2026-12-11 (user 「원본게임 폴더 / AI모드 폴더 이렇게 구분하자」): P = this dev checkout (src, build/development, development/),
# G = the game folder (tools/san14_paths.py), RT = G/AI_TacticsMod = the installed runtime folder (기능설정.ini, backup/, build/input_package,
# 관리.ps1). In the old layout (checkout inside the game folder) RT is P itself.
from san14_paths import GAME as G, RUNTIME as RT
def scenario_assets():
    import scenario_packs;return scenario_packs.shipped()
NAMES={'loader':'dinput8.dll','combat':'SAN14_CombatAI.dll','convenience':'SAN14_Convenience.dll','ccz':'SAN14_CCZ.dll','layout':'SAN14_Layout.dll','retired-modpack':'SAN14_ModPack.dll','retired-multiplay':'SAN14_Multiplay.dll','editor':'SAN14_ScenarioEditor.dll','host':'SAN14_Host.dll','retired-facing':'SAN14F_facing.dll','retired-extra-traits':'SAN14F_extra_traits.dll'}
# 2026-12-12: SAN14_Host.dll = service broker between our DLLs (no hooks), loaded by the loader right after Layout.
# 2026-12-02 user exception: SAN14_ScenarioEditor.dll (8th DLL) = in-game scenario editor, loaded by the loader after Layout.
# 2026-11-24 user: SAN14_Multiplay.dll (7th DLL) = 2P / network play state, loaded by the convenience module.
# 2026-11-13 user: SAN14_ModPack.dll (6th DLL) = other authors' patches (4계절 규칙 first), loaded by the convenience module.
# 2026-11-05 user exception: SAN14_Layout.dll (5th DLL) and the dinput8 loader (loads Layout first) are modules too.
# 'loader' = dinput8.dll only; it is bundled with 'layout' in practice (loader + layout + the three feature DLLs = all five).
# s70 (refactor stage 3): only the loader's entries. What our DLLs give each other goes through SAN14_Host.dll (src/service_contracts.h).
EXPORTS={'loader':['DirectInput8Create'],'layout':['SAN14LayoutGetApi','SAN14LayoutInitialize','SAN14LayoutPublish'],
         'combat':['AIInitialize','SAN14CombatGetApi'],
         'convenience':['AIInitialize','SAN14ConvenienceInitialize'],'ccz':['SAN14CczGetApi'],'retired-modpack':['SAN14ModPackGetApi'],'retired-multiplay':['SAN14MultiplayGetApi'],'retired-facing':['SAN14FeatureDescribe'],'retired-extra-traits':['SAN14FeatureDescribe'],'editor':['SAN14EditorAlone','SAN14EditorInitialize'],'host':['SAN14HostGetApi','SAN14HostInitialize']}
# 리팩토링 2단계 (2026-12-14): feature packages SAN14F_<id>.dll (src/package_<id>.cpp, src/package_api.h) are modules too, named
# by feature id (--modules ...,caravan-stay). The guarded Apply writes AI_TacticsMod/load_list.ini for them (SplitManage.ps1).
PACKAGES={q.stem[len('package_'):].replace('_','-'):'SAN14F_'+q.stem[len('package_'):]+'.dll' for q in sorted((P/'src').glob('package_*.cpp'))}
# s57 (2026-12-16): the package id modpack (SAN14F_modpack.dll) was also the short name of the retired SAN14_ModPack.dll; the update below then
# made the new DLL the retired one, which install deletes. The retired two have names of their own, and a package never takes a listed name.
assert not set(PACKAGES)&set(NAMES) and not {n.lower() for n in PACKAGES.values()}&{n.lower() for n in NAMES.values()},'A feature package id is already a module name'
NAMES.update(PACKAGES); EXPORTS.update({k:['SAN14FeatureDescribe'] for k in PACKAGES})
LOAD_LIST='AI_TacticsMod/load_list.ini'
DIAG_EXPORTS={'ccz':['SAN14CczDiagCrumbs']}   # diagnostic-only crash breadcrumb export (2026-11-04)
# 2026-12-04 user (멀티플레이·180 모드팩 탭 퇴역, 「그 둘은 코드로 남겨서 나중에 업그레이드」): still built, no longer staged or installed.
# install leaves them out of the package; the guarded Apply removes the owned copies; rollback puts the backed-up copies back.
# 2026-12-28 edui1228-17: SAN14F_facing.dll went into SAN14_ScenarioEditor.dll; same removal and rollback.
RETIRED={'retired-modpack','retired-multiplay','retired-facing','retired-extra-traits'}
RETIRED_NAMES={NAMES[k] for k in RETIRED}
def exports_ok(found,key): return found==EXPORTS[key] or sorted(found)==sorted(EXPORTS[key]+DIAG_EXPORTS.get(key,[]))
DIAG=P/'build/development/loader_split_diagnostic'; RELEASE=P/'build/development/loader_split'; GUI_BUILD=P/'build/development/installer'
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def code_sha(data):
    """Hash of a DLL without what every link changes: the link times, the checksum and the PDB record (guid, age, path). Not a PE = plain hash."""
    b=bytearray(data); u=lambda at: int.from_bytes(b[at:at+4],'little')
    if b[:2]!=b'MZ' or len(b)<0x40 or b[u(0x3C):u(0x3C)+4]!=b'PE\0\0': return hashlib.sha256(data).hexdigest()
    pe=u(0x3C); opt=pe+24; table=opt+int.from_bytes(b[pe+20:pe+22],'little'); rows=[table+40*k for k in range(int.from_bytes(b[pe+6:pe+8],'little'))]
    offset=lambda rva: next((u(r+20)+rva-u(r+12) for r in rows if u(r+12)<=rva<u(r+12)+u(r+16)),None)
    blank=[(pe+8,4),(opt+64,4)]                                          # COFF time, checksum (PE32+)
    if u(opt+112) and offset(u(opt+112)) is not None: blank.append((offset(u(opt+112))+4,4))   # export table time
    debug=offset(u(opt+160)) if u(opt+160) else None
    for at in range(debug,debug+u(opt+164),28) if debug is not None else ():
        blank.append((at+4,4))
        if u(at+12)==2: blank.append((u(at+24),u(at+16)))                # CodeView record
    for at,size in blank: b[at:at+size]=bytes(size)
    return hashlib.sha256(b).hexdigest()
def changed_modules():
    """Modules whose built diagnostic DLL holds other code than the installed one (local_install.ps1 -CheckOnly prints them)."""
    return [k for k,n in NAMES.items() if k not in RETIRED and (DIAG/n).exists() and
            (not (G/n).exists() or code_sha((DIAG/n).read_bytes())!=code_sha((G/n).read_bytes()))]
def read(p): return json.loads(p.read_text(encoding='utf-8-sig'))
def save(p,v): atomic_write(p,(json.dumps(v,ensure_ascii=False,indent=2)+'\n').encode('utf-8'))
def proof_path(version): return P/('build/'+version.replace('.','_')+'_installation.json')
def stage_path(version): return P/('build/local_stage_'+version.replace('.','_'))
def sources():
    paths=[q for q in (P/'src').rglob('*') if q.suffix in ('.cpp','.h','.inl','.asm')]
    paths+=sorted((P/'installer').glob('*.cs'))+[P/n for n in ('distribution/FeatureSelect.ps1','distribution/Manage.ps1','distribution/SplitManage.ps1')]
    return {q.relative_to(P).as_posix():sha(q) for q in paths}
def settings():
    raw=(RT/'기능설정.ini').read_bytes()
    text=raw.decode('utf-16' if raw.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig')
    for sec in ('combat','diagnostics','groups'):
        assert text.count('['+sec+']')<=1,'Duplicate ['+sec+'] section in 기능설정.ini'
    c=configparser.ConfigParser(interpolation=None,strict=False);c.read_string(text)
    values={s+'.'+k:v for s in c.sections() for k,v in c.items(s)}
    # user 2026-11-03: compare preservation semantically across the explicit
    # installer migration. The original INI bytes remain in the transaction backup.
    legacy=values.pop('game_flow.fast_menu',None)
    if legacy is not None: values.setdefault('performance.fast_menu',legacy)
    values.pop('performance.strategy_batch',None)
    # 2026-11-13: retired catalog keys (no longer read by the DLLs) are normalized by the Apply step (e.g.
    # extensions.scenery_skip 1 -> 0, local99); they are not user settings to preserve.
    try:
        items=json.loads((P/'development'/'installer_map.json').read_text(encoding='utf-8'))
        items=items if isinstance(items,list) else next(v for v in items.values() if isinstance(v,list))
        for it in items:
            if it.get('retired'): values.pop(it['section']+'.'+it['key'],None)
    except (OSError,ValueError,StopIteration,KeyError): pass
    return values
def set_diagnostics_on():
    """[groups] diagnostics=1 in the settings INI (UTF-16 file kept as is; every other character unchanged)."""
    import re
    ini=RT/'기능설정.ini'; raw=ini.read_bytes(); utf16=raw.startswith((b'\xff\xfe',b'\xfe\xff'))
    text=raw.decode('utf-16' if utf16 else 'utf-8-sig')
    start=text.index('[groups]'); end=text.find('\n[',start+1); end=len(text) if end<0 else end
    block,count=re.subn(r'(?m)^diagnostics\s*=.*?(\r?)$',lambda m:'diagnostics=1'+m.group(1),text[start:end])
    assert count==1,'[groups] diagnostics key not found once'
    new=text[:start]+block+text[end:]
    if new!=text:
        atomic_write(ini,new.encode('utf-16') if utf16 else (b'\xef\xbb\xbf' if raw.startswith(b'\xef\xbb\xbf') else b'')+new.encode('utf-8'))
def rdb_entries(data):
    """ScreenLayout.rdb index entries by KTID (same layout as distribution/SplitManage.ps1 Read-LayoutIndex)."""
    import struct
    at=struct.unpack_from('<I',data,8)[0]; out={}
    for _ in range(struct.unpack_from('<I',data,16)[0]):
        size=struct.unpack_from('<I',data,at+8)[0]
        out[struct.unpack_from('<I',data,at+36)[0]]=bytes(data[at:at+size]); at+=(size+3)&~3
    return out
def motion_groups(folder):
    """The index files a staged motion bind changes (tools/motion/duelbind.py): [{index,bank,bank_sha256,records}], [] without a bind."""
    q=folder/'duel_motion.json'
    if not q.is_file(): return []
    j=read(q); return j['indexes'] if j.get('format')==2 else [j]
def motion_files(groups):
    return sorted({n for g in groups for n in ('0002/%s.rdb'%g['index'],'0002/%s.rdb.bin%d'%(g['index'],g['bank']))})
def motion_state(root,groups):
    """2026-12-26: Apply never fails for a bind it had to leave out, so say what is really in the game: per index, true = our bank and every entry."""
    import base64
    out={}
    for g in groups:
        index=root/('0002/%s.rdb'%g['index']); bank=root/('0002/%s.rdb.bin%d'%(g['index'],g['bank']))
        now=rdb_entries(index.read_bytes()) if index.is_file() else {}
        out[g['index']]=out.get(g['index'],True) and bank.is_file() and sha(bank)==g['bank_sha256'] and all(now.get(int(r['ktid']))==base64.b64decode(r['patched_entry']) for r in g['records'])
    return out
def layout_index_change(before,after,records):
    """2026-11-05 local3: the guarded Apply may change the ScreenLayout index when a feature that is off in the running EXE build
    (traits9 on 1a4a447d, distribution/SplitManage.ps1 Get-GameBuildLayoutOff) gives its records back. Returns the changed KTIDs;
    every one must be a record of the package's own layout bundle, any other index change is a concurrent/foreign edit."""
    old,new=rdb_entries(before),rdb_entries(after)
    assert set(old)==set(new),'ScreenLayout index gained or lost entries'
    changed={k for k in old if old[k]!=new[k]}
    own={int(r['ktid']) for r in records}
    assert changed<=own,'ScreenLayout index changed outside the package records: '+', '.join('%08X'%k for k in sorted(changed-own))
    return changed
def unchanged(p):
    no_game(); assert sha(G/'SAN14CE_KO.exe')==ORIGINAL_SHA
    assert sources()==p['sources'],'Source changed after preparation; rebuild and prepare again'
    for name,h in p['before_hashes'].items(): assert sha(G/name)==h,'Concurrent update detected: '+name
    for name,h in p.get('motion_before',{}).items(): assert (sha(G/name) if (G/name).is_file() else None)==h,'Concurrent update detected: '+name
    if p.get('fresh'): assert not any((G/n).exists() for n in NAMES.values() if n not in p['before_hashes']),'Concurrent update detected: mod DLL appeared'
# 2026-12-11 user (wiped the game folder and reinstalled it from Steam): RT can be empty. bootstrap_runtime() refills it from the
# dev checkout's copy (DEV/AI_TacticsMod, else P): the Apply package, the user's ini files, the runtime assets the DLLs read
# (assets, fonts, data/season, data/merit = per-save sidecar data, scenario editor files) and a NOT installed record in the
# shape SplitManage Restore writes. Existing RT files are never overwritten; logs (data/performance, ai_trace) are not copied.
RUNTIME_SEED_DIRS=('build/input_package','assets','fonts','distribution/fonts','시나리오','data/season','data/merit','data/scenario_editor')
RUNTIME_SEED_FILES=('기능설정.ini','diagnostics.ini','progress_native.ini','release_features.json','사용안내.md')
def bootstrap_runtime(src=None):
    state_file=RT/'backup/input_state.json'
    if state_file.exists(): return False
    src=src or next((q for q in (P.parent/'AI_TacticsMod',P) if (q/'build/input_package/manifest.json').is_file()),None)
    assert src is not None,'Empty runtime folder and no dev copy of build/input_package to refill it from'
    assert not any((G/n).exists() for n in NAMES.values()),'Mod DLL present but no install record; restore AI_TacticsMod/backup first'
    copied=0
    for d in RUNTIME_SEED_DIRS:
        for q in (src/d).rglob('*') if (src/d).is_dir() else ():
            dst=RT/q.relative_to(src)
            if q.is_file() and not dst.exists(): dst.parent.mkdir(parents=True,exist_ok=True); shutil.copy2(q,dst); copied+=1
    for f in RUNTIME_SEED_FILES:
        if (src/f).is_file() and not (RT/f).exists(): RT.mkdir(parents=True,exist_ok=True); shutil.copy2(src/f,RT/f); copied+=1
    for f in data_top_files(src): 
        if not (RT/'data'/f.name).exists(): (RT/'data').mkdir(parents=True,exist_ok=True); shutil.copy2(f,RT/'data'/f.name); copied+=1
    (RT/'backup').mkdir(parents=True,exist_ok=True)
    save(state_file,dict(installed=False,installed_sha256=None,previous_sha256=None,exe_unchanged=True,modules={},release_version=None,install_backup=None))
    print('runtime folder refilled from %s (%d files)'%(src,copied)); return True
def data_top_files(src): return [q for q in (src/'data').glob('*') if q.is_file() and q.suffix.lower() in ('.ini','.tsv')] if (src/'data').is_dir() else []
def prepare(a):
    no_game(); proof=proof_path(a.version)
    bootstrap_runtime()
    assert not proof.exists() or read(proof)['status']!='installed_and_verified','Version already installed'
    modules=[m for m in a.modules.split(',') if m]; assert modules or a.gui or a.layout,'Nothing to install'
    assert all(m in EXPORTS for m in modules),'Modules: loader, layout, host, combat, convenience, ccz, editor, '+', '.join(PACKAGES)
    assert not set(modules)&RETIRED,'Retired modules ('+', '.join(sorted(RETIRED_NAMES))+') are no longer installed'
    assert sha(G/'SAN14CE_KO.exe')==ORIGINAL_SHA
    state=read(RT/'backup/input_state.json'); manifest=read(RT/'build/input_package/manifest.json')
    # 2026-11-05 user: a fresh install over a NOT installed baseline (a Steam update removed the mod DLLs; the install record says
    # installed:false) is supported. Every module is then new, rollback = remove the mod files, other mods' files are never touched.
    fresh=not state['installed']
    # 2026-12-04: the installer's Restore (SplitManage, v16.3.1) records release_version null once the mod is removed. A fresh install
    # over that record keeps the Apply package as its baseline and the record's own version for recovery / rollback (state_version).
    assert state['release_version']==manifest['release_version'] or (fresh and state['release_version'] is None),'Install record and Apply package versions differ'
    if fresh:
        assert set(modules)>=set(NAMES)-RETIRED,'Fresh install needs every module: --modules loader,layout,host,combat,convenience,ccz,editor'
        assert not any((G/n).exists() for n in NAMES.values()),'Mod DLL already present although the record says not installed'
    # 2026-11-01: SAN14_CCZ.dll is new; a baseline without it is installed with it once 'ccz' is listed.
    # A user may have manually installed a newer local DLL (2026-11-01 local14 CCZ). Never
    # treat it as the package baseline: only a module explicitly selected for replacement may
    # differ, its expected export surface must still match, and its exact bytes are backed up
    # and recorded for failure/user rollback. Every unselected module remains hash-strict.
    selected_overrides={}
    for key,name in NAMES.items():
        expected=manifest['split_modules']['files'].get(name)
        if expected is None: continue
        if fresh: continue
        actual=sha(G/name)
        if actual==expected: continue
        assert key in modules,'Installed DLL differs from Apply package: '+name
        assert exports_ok(exports(G/name),key),'Modified selected DLL has unexpected exports: '+name
        selected_overrides[name]={'sha256':actual,'package_sha256':expected,'size':(G/name).stat().st_size}
    # 2026-12-04: retired modules (modpack, multiplay) are no longer in the package; the first install after local386 hit this.
    assert fresh or all(n in manifest['split_modules']['files'] or k in modules for k,n in NAMES.items() if k not in RETIRED),'Add the new module: --modules ...,ccz,layout'
    settings()
    backup=RT/'backup'/('local_install_'+uuid.uuid4().hex); backup.mkdir()
    paths=[*(G/n for n in NAMES.values()),G/manifest['gui_installer']['file'],G/'0002/ScreenLayout.rdb',
        RT/'backup/input_state.json',RT/'기능설정.ini',RT/'diagnostics.ini',RT/'progress_native.ini',
        RT/'관리.ps1',RT/'SplitManage.ps1',RT/'FeatureSelect.ps1',RT/'load_list.ini']
    paths+=[q for q in (RT/'build/input_package').iterdir() if q.is_file()]
    hashes={}
    for q in paths:
        if not q.exists(): continue
        rel=q.relative_to(G).as_posix(); dst=backup/'files'/rel; dst.parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(q,dst); assert sha(dst)==sha(q); hashes[rel]=sha(q)
    stage=stage_path(a.version)
    if stage.exists(): shutil.rmtree(stage)
    shutil.copytree(RT/'build/input_package',stage)
    layout=None
    if a.layout:   # 2026-10-23: a rebuilt ScreenLayout bank (e.g. research/lord_change/layout_patch) replaces the staged one
        src=P/a.layout; j=read(src/'traits9_layout.json'); assert sha(src/'traits9_layout.bin')==j['bank_sha256'],'Layout bank hash mismatch'
        old=read(stage/'traits9_layout.json')
        # 2026-10-24 expert buttons: a bank may rebuild only the KTIDs it names in replaces_ktids.
        replaced=set(j.get('replaces_ktids',[])); assert replaced<={r['ktid'] for r in j['records']}
        assert all(r in j['records'] or r['ktid'] in replaced for r in old['records']),'Layout bank must keep every staged record'
        for n in ('traits9_layout.bin','traits9_layout.json'): shutil.copyfile(src/n,stage/n)
        m=read(stage/'manifest.json'); m['layout_patch'].update(bank_sha256=j['bank_sha256'],json_sha256=sha(stage/'traits9_layout.json'),
            merge=str(len(j['records']))+' ktid entries'); save(stage/'manifest.json',m)
        layout=dict(source=a.layout,bank_sha256=j['bank_sha256'],records=len(j['records']))
    if a.motion:   # 2026-12-17: the duel motion bind (tools/motion/duelbind.py): one KIDSSystemResource index entry + its bank record,
        # applied and removed by distribution/SplitManage.ps1 Get-MotionBindPlan; the files stay in the staged package from then on
        src=P/a.motion; j=read(src/'duel_motion.json'); assert j['format']==2 and all(sha(src/g['file'])==g['bank_sha256'] for g in j['indexes']),'Motion bank hash mismatch'
        for n in ['duel_motion.json']+[g['file'] for g in j['indexes']]: shutil.copyfile(src/n,stage/n)
    # 2026-12-26 (ships1226): the bind changes index files of 0002 and adds banks. An older package cannot take a newer bind's entries out,
    # so a rollback needs these files too. None = not there before.
    motion_before={}
    for rel in (motion_files(motion_groups(RT/'build/input_package')+motion_groups(stage)) if a.motion or fresh else []):
        q=G/rel; motion_before[rel]=sha(q) if q.is_file() else None
        if q.is_file(): dst=backup/'files'/rel; dst.parent.mkdir(parents=True,exist_ok=True); shutil.copyfile(q,dst); assert sha(dst)==motion_before[rel]
    save(proof,dict(status='prepared',version=a.version,motion_before=motion_before,baseline_version=manifest['release_version'],state_version=state['release_version'],modules=modules,
        gui=a.gui,release=a.release,fresh=fresh,diagnostics_on=a.diagnostics_on,note=a.note,layout=layout,stage=str(stage),stage_backup=str(backup),before_hashes=hashes,sources=sources(),
        settings_before=settings(),preexisting_selected_overrides=selected_overrides,
        installed=False,code_signed=False,gameplay_verified=False))
    print(json.dumps(dict(status='prepared',version=a.version,modules=modules,gui=a.gui,backup=str(backup),
        preexisting_selected_overrides=selected_overrides),ensure_ascii=False))
def installer_missing_keys(exe):   # non-retired installer_map keys not found (UTF-16) in an installer EXE
    items=json.loads((P/'development'/'installer_map.json').read_text(encoding='utf-8'))
    items=items if isinstance(items,list) else next(v for v in items.values() if isinstance(v,list))
    data=Path(exe).read_bytes()
    return [i['key'] for i in items if not i.get('retired') and i['key'].encode('utf-16-le') not in data]
def install(a):
    proof=proof_path(a.version); p=read(proof); assert p['status']=='prepared'; unchanged(p)
    stage=Path(p['stage']); manifest=read(stage/'manifest.json'); gui=manifest['gui_installer']['file']
    newest=max((P/n).stat().st_mtime for n in p['sources'])
    release=p.get('release',False); build=RELEASE if release else DIAG
    for m in p['modules']:
        f=build/NAMES[m]; assert f.stat().st_mtime>=newest,'Stale build: '+f.name
        assert (exports(f)==EXPORTS[m] if release else exports_ok(exports(f),m)),'Unexpected exports: '+f.name
        # SAN14_CCZ.dll writes through the convenience module's log_event (no day= writer of its own).
        # (the loader and Layout DLLs have no day= writer either: Layout is checked by its own diagnostic exports; Host logs through Layout)
        # feature packages log through Convenience (src/package_core.h): no writer of their own either
        assert release or m in ('ccz','loader','layout','editor','host') or m in PACKAGES or b'day=' in f.read_bytes(),'Diagnostic variant required: '+f.name
    if p['gui']: assert (GUI_BUILD/gui).stat().st_mtime>=newest,'Stale installer build'
    for key,name in NAMES.items():   # listed modules from the build, everything else as installed
        if key in RETIRED:   # 2026-12-04: not in the package any more (the stage is a copy of input_package)
            if (stage/name).exists(): (stage/name).unlink()
            continue
        if key not in p['modules'] and not (G/name).exists(): continue   # a module never installed (e.g. layout) is not staged
        shutil.copyfile(build/name if key in p['modules'] or (release and key=='loader') else G/name,stage/name)
    shutil.copyfile(GUI_BUILD/gui if p['gui'] else G/gui,stage/gui)
    # 2026-11-19 (local246): without -Gui the game folder keeps its old installer; local231..local245 left an 11-16 build that lacked
    # the 게임성 의용병 무리 item. Every installer_map key must be in the staged installer, else install with -Gui.
    missing=installer_missing_keys(stage/gui)
    assert not missing,'Installer EXE predates development/installer_map.json (missing keys: %s); install with -Gui.'%', '.join(missing[:8])
    hashes={n:sha(stage/n) for n in NAMES.values() if (stage/n).exists()}
    manifest.update(release_version=a.version,local_diagnostic_only=not release,dll_sha256=hashes['dinput8.dll'])
    manifest['supported_original_exe_sha256_all']=list(KNOWN_ORIGINAL_SHAS)   # 2026-11-05 build table; the legacy single field is kept
    if release: manifest['build_kind']='release'
    manifest['split_modules'].update(files=hashes)
    if p['modules']: manifest['split_modules']['runtime_log_writers_compiled_out']=release
    by_module=manifest['split_modules'].setdefault('source_sha256_by_module',{})
    for m in p['modules']: by_module[NAMES[m]]=p['sources']
    manifest['gui_installer']['sha256']=sha(stage/gui)
    manifest['feature_switches']['count']=(P/'distribution/FeatureSelect.ps1').read_text(encoding='utf-8-sig').count('@{Group=')
    # Native CCZ editor ships both-source catalog; directory/lazy reads keep game memory bounded.
    if 'ccz' in p['modules'] and (P/'assets/ccz/ccz_catalog.bin').exists():
        catalog=read(P/'assets/ccz/ccz_catalog.json')
        assert sha(P/'assets/ccz/ccz_catalog.bin')==catalog['sha256'],'CCZ catalog hash mismatch'
        manifest.setdefault('ccz_assets',{})['assets/ccz/ccz_catalog.bin']=catalog['sha256']
    # 2026-12-09 painted band portraits (SAN14_CCZ.dll reads assets/ccz/band_portraits.bin; tools/band_portraits_build.ps1).
    if 'ccz' in p['modules'] and (P/'assets/ccz/band_portraits.bin').exists():
        portraits=read(P/'assets/ccz/band_portraits.json')
        assert sha(P/'assets/ccz/band_portraits.bin')==portraits['sha256'],'band portrait asset hash mismatch'
        manifest.setdefault('ccz_assets',{})['assets/ccz/band_portraits.bin']=portraits['sha256']
    # 2026-12-18 report window skins (SAN14_Convenience.dll reads assets/advisor/skins.bin; tools/advisor_skins_build.py).
    if 'convenience' in p['modules'] and (P/'assets/advisor/skins.bin').exists():
        skins=read(P/'assets/advisor/skins.json')
        assert sha(P/'assets/advisor/skins.bin')==skins['sha256'],'advisor skins asset hash mismatch'
        manifest['advisor_assets']={'assets/advisor/skins.bin':skins['sha256']}
    # 2026-12-24 scenarios that come with the mod (SAN14_ScenarioEditor.dll reads assets/scenarios; tools/scenario_packs.py).
    if 'editor' in p['modules'] and (P/'assets/scenarios').exists(): manifest['scenario_assets']=scenario_assets()
    manifest.setdefault('local_changes',[]).append(dict(version=a.version,modules=p['modules'],gui=p['gui'],note=p['note'],
        date=datetime.now(timezone.utc).isoformat()))
    manifest['region_officers']['release_proof']=proof.relative_to(P).as_posix()
    save(stage/'manifest.json',manifest)
    backup=Path(p['stage_backup']); unchanged(p)
    try:
        for q in stage.iterdir():
            if q.is_file(): atomic_write(RT/'build/input_package'/q.name,q.read_bytes())
        # The runtime folder's assets are its own copy. Inert pictures: an older DLL does not read them, so a rollback leaves them.
        for name,digest in {**manifest.get('advisor_assets',{}),**manifest.get('scenario_assets',{})}.items():
            if (RT/name).exists() and sha(RT/name)==digest: continue
            (RT/name).parent.mkdir(parents=True,exist_ok=True); atomic_write(RT/name,(P/name).read_bytes())
        # 2026-12-26 자료실: the installer knows by this list what is received. The pictures here are the ones it names, or a later 「설치 / 적용」 would put back the served ones.
        if (P/'build/library/library.json').exists():
            import library_build; atomic_write(RT/'library.json',library_build.fits(scenarios=False).read_bytes())
        for name in RETIRED_NAMES:   # backed up at prepare (input_package files) and put back by rollback
            if (RT/'build/input_package'/name).exists(): (RT/'build/input_package'/name).unlink()
        for target,source in (('관리.ps1','Manage.ps1'),('SplitManage.ps1','SplitManage.ps1'),('FeatureSelect.ps1','FeatureSelect.ps1')):
            windows_script(P/'distribution'/source,RT/target)
        # Hand a validated manual local override to the guarded manager without relaxing its
        # ownership check. The original state file is already in the transaction backup and is
        # restored by the exception path; only explicitly selected/replaced modules are adopted.
        overrides=p.get('preexisting_selected_overrides',{})
        if overrides:
            state_file=RT/'backup/input_state.json'; owned=read(state_file)
            assert owned['release_version']==p['baseline_version'] and owned['installed']
            for name,info in overrides.items():
                assert name in [NAMES[m] for m in p['modules']]
                assert owned['modules'][name]==info['package_sha256'] and sha(G/name)==info['sha256']
                owned['modules'][name]=info['sha256']
            save(state_file,owned)
        no_game()
        r=subprocess.run(['powershell.exe','-NoProfile','-STA','-ExecutionPolicy','Bypass','-File',str(RT/'관리.ps1'),
            '-Action','Apply','-NonInteractive'],cwd=G,capture_output=True)
        log=P/('build/development/'+a.version.replace('.','_')+'_install.log'); log.write_bytes(r.stdout+r.stderr)
        assert r.returncode==0,'Guarded Apply failed; see '+str(log)
        if p['gui']: atomic_write(G/gui,(stage/gui).read_bytes())
        assert all(sha(G/n)==sha(RT/'build/input_package'/n)==h for n,h in hashes.items())
        if p.get('diagnostics_on'): set_diagnostics_on()   # user 2026-11-05: real-game log collection; no other key changes
        expected=dict(p['settings_before'])
        if p.get('diagnostics_on'): expected['groups.diagnostics']='1'
        after=settings(); assert all(after.get(k)==v for k,v in expected.items()),'Existing setting changed'
        assert sha(G/'SAN14CE_KO.exe')==ORIGINAL_SHA and sha(G/gui)==manifest['gui_installer']['sha256']
        current=read(RT/'backup/input_state.json'); assert current['release_version']==a.version and current['installed']
        assert not RETIRED_NAMES&set(current.get('modules',{})),'Apply still records a retired module'
        p['retired_removed']=sorted(n for n in RETIRED_NAMES if n in p['before_hashes'] and not (G/n).exists())
        for n in ('0002/ScreenLayout.rdb',):   # the index changes only with a new layout bank (--layout)
            # user 2026-11-05: a fresh install (mod was removed) re-applies the existing layout bank through the guarded Apply,
            # which records it in input_state['layout']; that index change is expected. Upgrades keep the strict check.
            if p.get('fresh') and current.get('layout'): continue
            if n in p['before_hashes'] and not p.get('layout') and sha(G/n)!=p['before_hashes'][n]:
                # user 2026-11-05 (local3): feature OFF in this EXE build gives the screen records back. Only the package's own
                # records may differ from the backup; the change is recorded so that rollback restores the index.
                changed=layout_index_change((backup/'files'/n).read_bytes(),(G/n).read_bytes(),read(RT/'build/input_package/traits9_layout.json')['records'])
                p['layout_index_changed']=sorted(changed)
        p['motion_bind']=motion_state(G,motion_groups(RT/'build/input_package'))
        # 2026-12-28 local778: an old bind was staged, Apply left it out, and the install still said it was verified
        assert not p.get('motion_before') or all(p['motion_bind'].values()),'The motion bind is not in the game: %s'%p['motion_bind']
    except BaseException:
        no_game()
        for name,h in p.get('motion_before',{}).items():
            if h is None:
                if (G/name).exists(): (G/name).unlink()
            elif not (G/name).exists() or sha(G/name)!=h: atomic_write(G/name,(backup/'files'/name).read_bytes())
        if p.get('fresh'):   # created mod files only (never any a file this installer does not own, e.g. the San14Sim session's version.dll)
            for n,h2 in hashes.items():
                if n not in p['before_hashes'] and (G/n).exists() and sha(G/n)==h2: (G/n).unlink()
        for name,h in p['before_hashes'].items():
            # A running, unchanged GUI must not prevent the remaining rollback.
            if (G/name).exists() and sha(G/name)==h: continue
            atomic_write(G/name,(backup/'files'/name).read_bytes())
        if LOAD_LIST not in p['before_hashes'] and (G/LOAD_LIST).exists(): (G/LOAD_LIST).unlink()   # made by this install's Apply
        p.update(status='rolled_back',installed=False); save(proof,p); raise
    p.update(status='installed_and_verified',installed=True,files=hashes,install_backup=current['install_backup'],
        installed_at=datetime.now(timezone.utc).isoformat(),settings_preserved=True,original_exe_unchanged=True,
        local_only=True,shared_zip_created=False,installed_apply_match=True)
    save(proof,p); print(json.dumps({k:p[k] for k in ('status','version','modules','gui','settings_preserved','motion_bind')},ensure_ascii=False))
    try: prune_backups(RT/'backup',apply=True)   # the install stands whatever happens here
    except Exception as e: print('old install backups not pruned: '+repr(e))

# Install backups (user 2026-12-17 「백업본은 15개까지만 보관하는걸로하자 최신순으로」): each install leaves local_install_<hex> (this script)
# and split_install_<hex> (관리.ps1 Apply). The newest 15 of each kind stay, and whatever the current install record names. A
# rollback reads the last install's backup only, and removing the mod reads none: the original index entries are in the mod's own
# manifests (original_entry). Only direct children with exactly these names are ever removed;
# every other folder in backup/ (named archives, the installer's split_restore_* copies) is left alone.
KEEP_BACKUPS=15
BACKUP_NAME=re.compile(r'(?:local|split)_install_[0-9a-f]{32}')
def backup_refs(folder): return {n for f in folder for n in BACKUP_NAME.findall(f.read_bytes().decode('utf-8','ignore')) if f.is_file()}
def prune_plan(root,keep=KEEP_BACKUPS):
    items=[]
    for e in os.scandir(root):
        s=e.stat(follow_symlinks=False)
        if BACKUP_NAME.fullmatch(e.name) and stat.S_ISDIR(s.st_mode) and not s.st_file_attributes&stat.FILE_ATTRIBUTE_REPARSE_POINT: items.append((s.st_ctime_ns,e.name))
    items.sort(reverse=True);names=[n for _,n in items];kept=set()
    for kind in ('local_install_','split_install_'): kept.update([n for n in names if n.startswith(kind)][:keep])
    kept|=backup_refs(q for q in (root/'input_state.json',root.parent/'build/input_package/manifest.json') if q.is_file())
    return sorted(kept&set(names)),[n for n in names if n not in kept]
def prune_backups(root,keep=KEEP_BACKUPS,apply=False):
    root=Path(root).resolve();assert root.name=='backup' and (root/'input_state.json').is_file(),'Not an install backup folder: '+str(root)
    kept,old=prune_plan(root,keep);size=0
    def writable(call,path,_): os.chmod(path,stat.S_IWRITE);call(path)
    for n in old:
        d=root/n;assert d.parent==root and BACKUP_NAME.fullmatch(n)
        size+=sum(q.stat().st_size for q in d.rglob('*') if q.is_file())
        if apply: shutil.rmtree(d,onerror=writable)
    print(json.dumps(dict(status='old_backups_removed' if apply else 'old_backups_listed',folder=str(root),kept=len(kept),old=len(old),mb=round(size/2**20)),ensure_ascii=False))
    return kept,old
def prune(a):
    """prune <folder>: the runtime folder's backup/ by default ("runtime"), or "dev" = the development checkout's backup/, which no install
    has written since 2026-12-11; its installs are all older than the runtime's newest 15, so only the ones a record names stay."""
    assert a.version in ('runtime','dev')
    if a.version=='runtime': prune_backups(RT/'backup',apply=not a.dry_run)
    else: prune_backups(P.parent/'AI_TacticsMod'/'backup',0,apply=not a.dry_run)
def recover_prepared(proof,p):
    """Recover a known interrupted DLL/GUI transaction, including partial rollback.

    User 2026-10-26: a locked, unmodified GUI interrupted rollback after the DLLs
    were restored but before Apply metadata. Validate old/staged ownership first.
    """
    assert p['status']=='prepared' and not p.get('layout'),'Prepared layout recovery requires its layout-specific evidence'
    no_game(); assert sha(G/'SAN14CE_KO.exe')==ORIGINAL_SHA
    backup=Path(p['stage_backup']).resolve();stage=Path(p['stage']).resolve()
    assert backup.is_relative_to((RT/'backup').resolve()) and stage.is_relative_to((P/'build').resolve())
    versions={p['version'],p['baseline_version'],p.get('state_version',p['baseline_version'])}   # 2026-12-04: + the record's own (null after a removal)
    manifest=read(RT/'build/input_package/manifest.json');state=read(RT/'backup/input_state.json')
    assert manifest['release_version'] in versions and state['release_version'] in versions,'Another install is current'
    owned={NAMES[m] for m in p['modules']}
    if p.get('release'): owned.add(NAMES['loader'])
    assert all(sha(G/n)==p['before_hashes'][n] for n in NAMES.values() if n not in owned and n in p['before_hashes'] and n not in RETIRED_NAMES),'Another module changed'
    config={'AI_TacticsMod/기능설정.ini','AI_TacticsMod/diagnostics.ini','AI_TacticsMod/progress_native.ini',LOAD_LIST}   # load_list.ini: below
    if LOAD_LIST in p['before_hashes'] and (G/LOAD_LIST).exists() and sha(G/LOAD_LIST)!=p['before_hashes'][LOAD_LIST]:
        contents_load=(Path(p['stage_backup'])/'files'/LOAD_LIST).read_bytes()
    else: contents_load=None
    contents={};before={};saved_settings=settings()
    for name,h in p['before_hashes'].items():
        target=(G/name).resolve();source=(backup/'files'/name).resolve()
        assert target.is_relative_to(G.resolve()) and source.is_relative_to(backup)
        assert sha(source)==h,'Backup hash mismatch: '+name
        current=sha(target) if target.exists() else None
        if current==h or name in config: continue
        allowed={h}
        if Path(name).name in RETIRED_NAMES: allowed.add(None)   # 2026-12-04: the interrupted install already removed a retired module
        if name in owned or (p.get('gui') and name==manifest['gui_installer']['file']):
            allowed.add(sha(stage/name))
        elif name.startswith('AI_TacticsMod/build/input_package/'):
            allowed.add(sha(stage/Path(name).name))
        elif name=='AI_TacticsMod/backup/input_state.json':
            assert read(target)['release_version'] in versions
            allowed.add(current)
        assert current in allowed,'Unrecognized concurrent update: '+name
        contents[name]=source.read_bytes();before[name]=target.read_bytes() if target.exists() else None
    written=[]
    try:
        for name,data in contents.items():atomic_write(G/name,data);written.append(name)
        # load_list.ini (2026-12-14): back to the backed-up file, or gone when there was none (the Apply made it)
        if contents_load is not None: before[LOAD_LIST]=(G/LOAD_LIST).read_bytes();atomic_write(G/LOAD_LIST,contents_load);written.append(LOAD_LIST)
        elif LOAD_LIST not in p['before_hashes'] and (G/LOAD_LIST).exists(): before[LOAD_LIST]=(G/LOAD_LIST).read_bytes();(G/LOAD_LIST).unlink();written.append(LOAD_LIST)
        old=read(RT/'build/input_package/manifest.json');old_state=read(RT/'backup/input_state.json')
        assert old['release_version']==p['baseline_version'] and old_state['release_version']==p.get('state_version',p['baseline_version'])
        overrides=p.get('preexisting_selected_overrides',{})
        assert all(sha(RT/'build/input_package'/n)==h and
            (not (G/n).exists() if p.get('fresh') else sha(G/n)==(p['before_hashes'][n] if n in overrides else h))
            for n,h in old['split_modules']['files'].items())
        assert settings()==saved_settings
    except BaseException:
        for name in reversed(written):
            if before[name] is None: (G/name).unlink()
            else: atomic_write(G/name,before[name])
        raise
    p.update(status='rolled_back_prepared_install',installed=False,recovered_to=p['baseline_version'],recovery_settings_preserved=True)
    save(proof,p)
    print(json.dumps({'status':p['status'],'restored_version':p['baseline_version'],'settings_preserved':True}))

def rollback(a):
    """Undo the current last install from its verified backup, preserving settings.

    2026-10-24: expert layout local3 crashed before the added button factory.
    This uses the shared installer, never a session-specific copying script.
    """
    no_game(); proof=proof_path(a.version); p=read(proof)
    if p['status']=='prepared':return recover_prepared(proof,p)
    assert p['status']=='installed_and_verified' and p.get('installed')
    current=read(RT/'build/input_package/manifest.json'); state=read(RT/'backup/input_state.json')
    assert current['release_version']==state['release_version']==a.version
    assert all(sha(G/n)==p['files'][n]==current['split_modules']['files'][n] for n in NAMES.values() if n in p['files']),'Concurrent install detected'
    backup=Path(p['stage_backup']).resolve(); assert backup.is_relative_to((RT/'backup').resolve())
    owned={NAMES[m] for m in p['modules']}
    if p.get('release'): owned.add(NAMES['loader'])
    # Other modules must already equal the prior version and remain untouched.
    assert all(p['before_hashes'][n]==p['files'][n] for n in NAMES.values() if n not in owned and n in p['before_hashes'] and n in p['files'])
    restore=[n for n in p['before_hashes'] if n.startswith('AI_TacticsMod/build/input_package/')]
    added=sorted(n for n in owned if n not in p['before_hashes'])   # e.g. SAN14_CCZ.dll over a baseline without it
    # load_list.ini (2026-12-14, written by Apply): back to the backed-up file, or removed when the install created it
    if LOAD_LIST in p['before_hashes']: restore.append(LOAD_LIST)
    elif (G/LOAD_LIST).exists(): added.append(LOAD_LIST)
    restore+=sorted(n for n in owned if n in p['before_hashes'])+['AI_TacticsMod/backup/input_state.json']
    restore+=sorted(n for n in RETIRED_NAMES if n in p['before_hashes'] and n not in p['files'])   # 2026-12-04: removed by this install's Apply
    if p.get('layout') or p.get('layout_index_changed'): restore+=['0002/ScreenLayout.rdb']   # local3: also when Apply gave records back
    if p.get('gui'): restore+=[current['gui_installer']['file']]
    motion=p.get('motion_before',{}); known={**p['before_hashes'],**motion}
    restore+=sorted(n for n,h in motion.items() if h); added+=sorted(n for n,h in motion.items() if h is None and (G/n).exists())
    contents={}
    for name in restore:
        source=backup/'files'/name
        assert sha(source)==known[name],'Backup hash mismatch: '+name
        contents[name]=source.read_bytes()
    settings_before=settings()
    protected={n:sha(G/n) for n in NAMES.values() if n not in owned and (G/n).exists()}
    before={n:(G/n).read_bytes() if (G/n).exists() else None for n in restore+added}   # a retired module removed by Apply: None
    try:
        for name in restore: atomic_write(G/name,contents[name])
        for name in added: (G/name).unlink()
        old=read(RT/'build/input_package/manifest.json'); old_state=read(RT/'backup/input_state.json')
        assert old['release_version']==p['baseline_version'] and old_state['release_version']==p.get('state_version',p['baseline_version'])
        overrides=p.get('preexisting_selected_overrides',{})
        assert all(sha(RT/'build/input_package'/n)==h and
            (not (G/n).exists() if p.get('fresh') else sha(G/n)==(p['before_hashes'][n] if n in overrides else h))
            for n,h in old['split_modules']['files'].items())
        assert settings()==settings_before
        assert all(sha(G/n)==h for n,h in protected.items())
        assert sha(G/'SAN14CE_KO.exe')==ORIGINAL_SHA
        if p.get('layout'):
            # Prior screen records are a byte-for-byte prefix of the additive
            # bank. Validate every indexed record against the restored bundle.
            import sys
            sys.path.insert(0,str(P/'research/speed_buttons'))
            import g1t
            g1t._rows=None
            layout=read(RT/'build/input_package/traits9_layout.json')
            bank=(RT/'build/input_package/traits9_layout.bin').read_bytes()
            assert hashlib.sha256(bank).hexdigest()==layout['bank_sha256']
            for r in layout['records']:assert g1t.raw_entry(r['ktid'])==bank[r['offset']:r['offset']+r['size']]
    except BaseException:
        for name in reversed(restore+added):
            if before[name] is None:
                if (G/name).exists(): (G/name).unlink()
            else: atomic_write(G/name,before[name])
        raise
    p.update(status='rolled_back_user_report',installed=False,rolled_back_to=p['baseline_version'],
        rollback_settings_preserved=True,rollback_protected_modules=protected)
    save(proof,p)
    print(json.dumps({'status':p['status'],'restored_version':p['baseline_version'],
        'settings_preserved':True,'other_modules_preserved':True,'layout_restored':bool(p.get('layout')),
        'local_overrides_restored':sorted(p.get('preexisting_selected_overrides',{}))}))

SWITCH_SKIP_DIRS=('AI_TacticsMod/docs/',)
def switch_files(root):
    """Package files the switch copies: everything except the project documents (README/사용안내/docs), which stay as they are."""
    out=[]
    for q in sorted(root.rglob('*')):
        if not q.is_file(): continue
        rel=q.relative_to(root).as_posix()
        if rel.startswith(SWITCH_SKIP_DIRS): continue
        if rel.startswith('AI_TacticsMod/') and rel.count('/')==1 and rel.lower().endswith('.md'): continue
        out.append(rel)
    return out
def run_manager(action,tag):
    no_game()
    r=subprocess.run(['powershell.exe','-NoProfile','-STA','-ExecutionPolicy','Bypass','-File',str(RT/'관리.ps1'),
        '-Action',action,'-GameDirectory',str(G),'-NonInteractive'],cwd=G,capture_output=True)
    log=P/('build/development/switch_'+tag+'_'+action.lower()+'.log'); log.parent.mkdir(parents=True,exist_ok=True)
    log.write_bytes(r.stdout+r.stderr)
    return r.returncode,log
def switch_package(a):
    """user 2026-11-10 (F4): install another released package (e.g. updates/v15.7.1/files) the way the installer's version
    change does it: the CURRENT 관리.ps1 Restore (original index/DLLs back), copy the package files (project documents are
    never overwritten), the PACKAGE's 관리.ps1 Apply, then verify the five DLLs, the installer and the state against the
    package manifest. Everything it overwrites is copied first to backup/switch_<version>_<time>/files."""
    src=Path(a.version).resolve()   # relative to the current directory
    assert (src/'AI_TacticsMod/관리.ps1').is_file() and (src/'AI_TacticsMod/build/input_package/manifest.json').is_file(),\
        'Not a release package folder (needs AI_TacticsMod/관리.ps1 and build/input_package/manifest.json): '+str(src)
    assert not src.is_relative_to(G.resolve()) or {'updates','build'} & set(src.relative_to(G.resolve()).parts),\
        'Package folder inside the game folder must be under an updates or build folder'
    target=read(src/'AI_TacticsMod/build/input_package/manifest.json'); version=target['release_version']
    files=switch_files(src)
    tag=version.replace('.','_')+'_'+datetime.now().strftime('%Y%m%d_%H%M%S')
    backup=RT/'backup'/('switch_'+tag)
    keep=sorted(set(files)|{'AI_TacticsMod/기능설정.ini','AI_TacticsMod/backup/input_state.json','0002/ScreenLayout.rdb',*NAMES.values()})
    keep=[rel for rel in keep if (G/rel).is_file()]
    current=read(RT/'backup/input_state.json').get('release_version') if (RT/'backup/input_state.json').is_file() else None
    plan=dict(status='switch_dry_run' if a.dry_run else 'switching',from_version=current,to_version=version,package=str(src),
        files=len(files),skipped_documents=sum(1 for q in src.rglob('*') if q.is_file())-len(files),backup=str(backup),backed_up=len(keep))
    if a.dry_run:
        print(json.dumps(plan,ensure_ascii=False)); return
    no_game(); assert sha(G/'SAN14CE_KO.exe')==ORIGINAL_SHA,'Original EXE changed'
    for rel in keep:
        dest=backup/'files'/rel; dest.parent.mkdir(parents=True,exist_ok=True); shutil.copy2(G/rel,dest)
    save(backup/'switch.json',plan)
    settings_before=settings()
    if (RT/'관리.ps1').is_file():
        rc,log=run_manager('Restore',tag)
        assert rc==0,'Current 관리.ps1 Restore failed (nothing copied yet); see '+str(log)
    for rel in files: atomic_write(G/rel,(src/rel).read_bytes())
    rc,log=run_manager('Apply',tag)
    assert rc==0,version+' 관리.ps1 Apply failed; files before the switch are in '+str(backup/'files')+'; see '+str(log)
    m=read(RT/'build/input_package/manifest.json'); assert m['release_version']==version
    bad=[n for n,h in m['split_modules']['files'].items() if not (G/n).is_file() or sha(G/n)!=h]
    gui=m.get('gui_installer',{})
    if gui.get('file') and (G/gui['file']).is_file() and sha(G/gui['file'])!=gui.get('sha256'): bad.append(gui['file'])
    state=read(RT/'backup/input_state.json')
    assert not bad,'Installed files differ from the package manifest: '+', '.join(bad)
    assert state['release_version']==version and state['installed'],'State does not record '+version
    assert sha(G/'SAN14CE_KO.exe')==ORIGINAL_SHA
    after=settings(); changed=sorted(k for k,v in settings_before.items() if after.get(k)!=v)
    plan.update(status='switched_and_verified',settings_changed=changed,installed_at=datetime.now(timezone.utc).isoformat())
    save(backup/'switch.json',plan); print(json.dumps(plan,ensure_ascii=False))

if __name__=='__main__':
    ap=argparse.ArgumentParser(); ap.add_argument('action',choices=('prepare','install','rollback','switch-package','prune')); ap.add_argument('version',help='version, the package folder for switch-package, or runtime / dev for prune')
    ap.add_argument('--modules',default=''); ap.add_argument('--gui',action='store_true'); ap.add_argument('--note',default='')
    ap.add_argument('--release',action='store_true')
    ap.add_argument('--diagnostics-on',action='store_true',help='install sets [groups] diagnostics=1 (nothing else in 기능설정.ini)')
    ap.add_argument('--layout',default='',help='folder with a rebuilt traits9_layout.bin/.json (keeps every staged record)')
    ap.add_argument('--motion',default='',help='folder with duel_motion.bin/.json (tools/motion/duelbind.py)')
    ap.add_argument('--dry-run',action='store_true',help='switch-package, prune: print what would change, change nothing')
    a=ap.parse_args(); {'prepare':prepare,'install':install,'rollback':rollback,'switch-package':switch_package,'prune':prune}[a.action](a)
