"""Package only mod-owned files, using a Python-free PowerShell manager."""
import sys as _s14sys,os as _s14os;_s14sys.path.insert(0,_s14os.path.dirname(_s14os.path.abspath(__file__)));from san14_paths import GAME as _S14_GAME  # layout-sep 2026-12-11
from pathlib import Path
import argparse,hashlib,json,zipfile,re,posixpath

PROJECT=Path(__file__).resolve().parents[1]
GAME=_S14_GAME
parser=argparse.ArgumentParser()
parser.add_argument('--payload',type=Path,default=PROJECT/'build/input_package')
parser.add_argument('--local-diagnostic-candidate',action='store_true',
    help='Package runtime-diagnostic DLLs only under build/local_candidates, never dist.')
# User 2026-11-01: no more _noexe packages; every release carries the installer EXE.
parser.add_argument('--report',type=Path,help='Keep a version-specific packaging receipt under build.')
ARGS=parser.parse_args()
PAYLOAD=ARGS.payload.resolve();WITHOUT_GUI=False
assert PAYLOAD.is_relative_to((PROJECT/'build').resolve())
manifest=json.loads((PAYLOAD/'manifest.json').read_text(encoding='utf-8'))
if manifest.get('local_diagnostic_only') and not ARGS.local_diagnostic_candidate:
    raise RuntimeError('Local runtime diagnostics must never be distributed.')
if ARGS.local_diagnostic_candidate:
    assert manifest.get('local_diagnostic_only'),'Local diagnostic candidate requires local_diagnostic_only manifest.'
if manifest.get('release_version')=='v12.22-rc3' and (PROJECT/'data/diagnostics/v12_22_rc3_crash_rollback.json').exists():
    raise RuntimeError('v12.22-rc3 expert-entry crash reported; this release is quarantined.')
if manifest.get('release_version')=='v11.11' and (PROJECT/'data/diagnostics/v11_11_crash_rollback.json').exists():
    raise RuntimeError('v11.11 demo-start crash confirmed; release packaging is blocked.')
dll=(PAYLOAD/'dinput8.dll').read_bytes()
assert hashlib.sha256(dll).hexdigest()==manifest['dll_sha256']
combat_dll=None
if manifest.get('split_modules'):
    combat_dll=(PAYLOAD/'SAN14_CombatAI.dll').read_bytes()
    assert hashlib.sha256(combat_dll).hexdigest()==manifest['split_modules']['files']['SAN14_CombatAI.dll']
def windows_text(path,bom=False):
    text=path.read_text(encoding='utf-8-sig').replace('\r\n','\n').replace('\n','\r\n')
    return (b'\xef\xbb\xbf' if bom else b'')+text.encode('utf-8')
assert not manifest.get('assets'), 'Current releases must not carry reference text assets.'
files={}
# User 2026-11-09: releases ship only the installer EXE as the entry point; no .cmd launchers.
for name,source in (('관리.ps1','Manage.ps1'),('진단.ps1','Diagnose.ps1'),
                    ('SplitManage.ps1','SplitManage.ps1'),('FeatureSelect.ps1','FeatureSelect.ps1')):
    files['AI_TacticsMod/'+name]=windows_text(PROJECT/'distribution'/source,True)
for name,digest in manifest['split_modules']['files'].items():
    assert name in ('dinput8.dll','SAN14_CombatAI.dll','SAN14_Convenience.dll','SAN14_CCZ.dll','SAN14_Layout.dll','SAN14_ModPack.dll','SAN14_Multiplay.dll','SAN14_ScenarioEditor.dll','SAN14_Host.dll') or __import__('re').fullmatch(r'SAN14F_[A-Za-z0-9_]{1,20}\.dll',name)   # 2026-12-14: feature packages
    data=(PAYLOAD/name).read_bytes();assert hashlib.sha256(data).hexdigest()==digest
    files['AI_TacticsMod/build/input_package/'+name]=data
files['AI_TacticsMod/build/input_package/manifest.json']=(PAYLOAD/'manifest.json').read_bytes()
# 2026-11-01: SAN14_CCZ.dll reads its sprite atlas from AI_TacticsMod/assets (credits: 조조전 6.6, 신조조전 7.0).
for name,digest in manifest.get('ccz_assets',{}).items():
    data=(PROJECT/name).read_bytes();assert hashlib.sha256(data).hexdigest()==digest,name
    files['AI_TacticsMod/'+name]=data
# 2026-12-26 (ships1226-30): a release carries the list of 자료실 in place of the unit pictures, the band portraits and 확대전장 (tools/library_build.py).
if manifest.get('library'):
    data=(PAYLOAD/'library.json').read_bytes();assert hashlib.sha256(data).hexdigest()==manifest['library']['sha256'],'library.json'
    files['AI_TacticsMod/library.json']=data
if not ARGS.local_diagnostic_candidate:
    assert manifest.get('library') and not manifest.get('ccz_assets') and not any('/battles/' in n for n in manifest.get('scenario_assets',{})),'A release takes these from 자료실.'
# 2026-12-18: the report window's skins (SAN14_Convenience.dll; a missing file only leaves the default look).
for name,digest in manifest.get('advisor_assets',{}).items():
    assert name=='assets/advisor/skins.bin',name
    data=(PROJECT/name).read_bytes();assert hashlib.sha256(data).hexdigest()==digest,name
    files['AI_TacticsMod/'+name]=data
# 2026-12-24: the scenarios that come with the mod (SAN14_ScenarioEditor.dll copies them into 시나리오; tools/scenario_packs.py).
for name,digest in manifest.get('scenario_assets',{}).items():
    assert __import__('re').fullmatch(r'assets/scenarios/(battles|seungrii)/[^/\\]+\.(s14scn|txt)',name),name
    data=(PROJECT/name).read_bytes();assert hashlib.sha256(data).hexdigest()==digest,name
    files['AI_TacticsMod/'+name]=data
# v15.17: SAN14_ModPack.dll and the season bake read AI_TacticsMod/data/season (4계절 패치 data, wprkfdid12-ux; our compiled shaders).
for name,digest in manifest.get('season_assets',{}).items():
    assert name.startswith('data/season/') and name.lower().endswith(('.dds','.cso','.dat')),name
    data=(PROJECT/name).read_bytes();assert hashlib.sha256(data).hexdigest()==digest,name
    files['AI_TacticsMod/'+name]=data
assert 'SAN14_ModPack.dll' not in manifest['split_modules']['files'] or 'data/season/SeasonRules.dat' in manifest.get('season_assets',{}),'SAN14_ModPack.dll needs data/season'
# Installer update/rollback (v15): per-release feature catalogue for the changed-feature colours.
if (PAYLOAD/'release_features.json').exists():
    files['AI_TacticsMod/release_features.json']=(PAYLOAD/'release_features.json').read_bytes()
for name,key in (('traits9_layout.bin','bank_sha256'),('traits9_layout.json','json_sha256')):
    data=(PAYLOAD/name).read_bytes();assert hashlib.sha256(data).hexdigest()==manifest['layout_patch'][key]
    files['AI_TacticsMod/build/input_package/'+name]=data
# 2026-12-17: the duel motion bind (tools/motion/duelbind.py; SplitManage Get-MotionBindPlan applies and removes it).
if (PAYLOAD/'duel_motion.json').exists():
    bind=json.loads((PAYLOAD/'duel_motion.json').read_text(encoding='utf-8'))
    # user 2026-12-28 「모델링은 선택해서 받는게 아니라 다운받기 누르면 전체 다받는식으로해줘」: the ships and the troops are always in the package, all of them.
    assert {g.get('part') for g in bind['indexes']}>={'ships','troops'},'duel_motion.json lacks the ship or troop models (tools/motion/duelbind.py)'
    for g in bind['indexes']:
        data=(PAYLOAD/g['file']).read_bytes();assert hashlib.sha256(data).hexdigest()==g['bank_sha256'],g['file']
        files['AI_TacticsMod/build/input_package/'+g['file']]=data
    files['AI_TacticsMod/build/input_package/duel_motion.json']=(PAYLOAD/'duel_motion.json').read_bytes()
# Current releases use 기능설정.ini; old installations retain legacy fallback files.
for document in ('FEATURE_SWITCHES.md','COMBAT_AI.md','DOMESTIC.md','REGION_OFFICERS.md',
                 'SPEED_AND_SAVE.md','EXPERT_SETTINGS.md','EXTENSIONS.md','UNIFIED_PERSONNEL.md',
                 'CHANGES_ALL.md','MOD_CHANGES_VS_ORIGINAL.md','DAMAGE_PREVIEW.md','BUILDING_DESTRUCTION.md','CREDITS.md'):
    files['AI_TacticsMod/docs/'+document]=windows_text(PROJECT/'docs'/document,True)
files['AI_TacticsMod/README.md']=windows_text(PROJECT/'README.md',True)
files['AI_TacticsMod/사용안내.md']=windows_text(PROJECT/'사용안내.md',True)
files['AI_TacticsMod/docs/읽어주세요.txt']=windows_text(PROJECT/'distribution/읽어주세요.txt',True)
files['AI_TacticsMod/docs/README.md']=windows_text(PROJECT/'docs/PACKAGE_INDEX.md',True)
# User 2026-12-03: the scenario editor panel uses bundled Noto Sans KR (SIL OFL 1.1, loaded FR_PRIVATE).
for font in ('NotoSansKR-Regular.ttf','NotoSansKR-Bold.ttf','OFL.txt'):
    files['AI_TacticsMod/fonts/'+font]=(PROJECT/'distribution/fonts'/font).read_bytes()
# User 2026-12-17 「실게임 미확인 이런건 왜넣는거야.. 배포판에 제발 쓸데없는 말좀 적지마」: public text says what the player gets, never the
# state of our checks (docs/PUBLISH.md).
for name,text in [(q,(PROJECT/q).read_text(encoding='utf-8-sig')) for q in ('README.md','docs/RELEASE_NOTES.md','docs/CHANGES_ALL.md','distribution/읽어주세요.txt')]:
    hit=re.search(r'.{0,30}(?:실게임|실제 게임에서|게임 확인|미확인|장시간|장기 플레이|모의 검사|진단 로그|진단판|확인하지 않았).{0,30}',text)
    if hit:raise RuntimeError(name+': public text must not report our check state: '+hit.group(0))
# User 2026-10-29: every release names the other mods it borrowed from (docs/CREDITS.md).
credits=[l for l in (PROJECT/'docs/CREDITS.md').read_text(encoding='utf-8-sig').splitlines() if l.startswith('- ')]
assert credits,'docs/CREDITS.md lists no credited features.'
for name in ('AI_TacticsMod/README.md','AI_TacticsMod/docs/읽어주세요.txt'):
    missing=[l for l in credits if l not in files[name].decode('utf-8-sig').splitlines()]
    if missing:raise RuntimeError(name+' lacks credits from docs/CREDITS.md: '+'; '.join(missing))
installer_credits=re.findall(r'^\* `(\w+)` = (.+)$',(PROJECT/'docs/CREDITS.md').read_text(encoding='utf-8-sig'),re.M)
assert installer_credits,'docs/CREDITS.md lists no installer credits.'
for path,pattern in (('installer/InstallerGui.cs','"{}",'),('distribution/FeatureSelect.ps1',"Key='{}';")):
    rows=(PROJECT/path).read_text(encoding='utf-8-sig').splitlines()
    for key,source in installer_credits:
        if not any(pattern.format(key) in row and '출처: '+source in row for row in rows):
            raise RuntimeError(path+' feature '+key+' lacks "출처: '+source+'".')
if manifest.get('gui_installer') and not WITHOUT_GUI:
    gui_bytes=(PAYLOAD/manifest['gui_installer']['file']).read_bytes()
    # User 2026-10-30: feature notes alone do not establish a complete credits tab.
    for line in credits:
        if line.encode('utf-16-le') not in gui_bytes:
            raise RuntimeError('Installer EXE lacks credits tab line: '+line+'; rebuild it.')
    # 2026-11-19: the installer must carry every catalog item (a stale EXE hid new features; docs/MOD_DEV_LESSONS.md G).
    catalog=json.loads((PROJECT/'development/installer_map.json').read_text(encoding='utf-8'))
    catalog=catalog if isinstance(catalog,list) else next(v for v in catalog.values() if isinstance(v,list))
    stale=[i['key'] for i in catalog
           if not i.get('retired') and i['key'].encode('utf-16-le') not in gui_bytes]
    if stale:raise RuntimeError('Installer EXE predates development/installer_map.json (missing: '+', '.join(stale[:8])+'); rebuild it.')
    for source in sorted({source for _,source in installer_credits}):
        if ('출처: '+source).encode('utf-16-le') not in gui_bytes:
            raise RuntimeError('Installer EXE predates docs/CREDITS.md ("출처: '+source+'"); rebuild it.')
if manifest.get('gui_installer') and not WITHOUT_GUI:
    gui=(PAYLOAD/manifest['gui_installer']['file']).read_bytes()
    assert hashlib.sha256(gui).hexdigest()==manifest['gui_installer']['sha256']
    files[manifest['gui_installer']['file']]=gui
assert manifest.get('gui_installer') and not WITHOUT_GUI,'Releases need the installer EXE (no .cmd launchers since 2026-11-09).'
ROOT={manifest['gui_installer']['file']}
# Extracting the package keeps the root limited to the installer EXE.
files={('AI_TacticsMod/docs/'+name if '/' not in name and name not in
        ROOT else name):data for name,data in files.items()}
if manifest.get('feature_switches'):
    # Workspace-only evidence links remain plain labels in the recipient's copy.
    for name in list(files):
        if name.endswith('.md'):
            def packaged_link(match):
                target=match[2].strip('<>')
                if re.match(r'^[A-Za-z][\w+.-]*:',target) or target.startswith('#'):
                    return match[0]
                resolved=posixpath.normpath(posixpath.join(posixpath.dirname(name),target.split('#',1)[0]))
                return match[0] if resolved in files else match[1]
            content=files[name].decode('utf-8-sig')
            files[name]=b'\xef\xbb\xbf'+re.sub(r'\[([^\]\n]+)\]\(([^\n]*?)\)',packaged_link,content).encode('utf-8')
if manifest.get('gui_installer') and not WITHOUT_GUI:
    # v12.8: the GUI installer copies exactly these files when the game lives elsewhere.
    files['AI_TacticsMod/package_files.txt']=('\r\n'.join(sorted(files))+'\r\n').encode('utf-8')
target=(PROJECT/'build/local_candidates' if ARGS.local_diagnostic_candidate else PROJECT/'dist')/('SAN14_AI_'+manifest['release_version']+'_integrated.zip')
target.parent.mkdir(parents=True,exist_ok=True)
if target.exists():raise FileExistsError('Existing dist archives are protected: '+str(target))
# user 2026-12-19: no token or key in a release (checked on the exact bytes that go into the ZIP).
import check_secrets
leaks=[hit for name,data in files.items() for hit in check_secrets.scan(name,data)]
if leaks:raise RuntimeError('Secret in the release: '+', '.join(name+' ('+kind+')' for name,kind in leaks))
with zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED) as archive:
    for name,data in files.items():archive.writestr(name,data)
with zipfile.ZipFile(target) as archive:
    assert not [n for n in archive.namelist() if n.lower().endswith(('.cmd','.bat'))],'No .cmd/.bat in releases (user 2026-11-09).'
    assert set(archive.namelist())==set(files)
    for name,data in files.items():assert archive.read(name)==data
report={'release_version':manifest['release_version'],'zip':str(target),'zip_sha256':hashlib.sha256(target.read_bytes()).hexdigest(),
        'files':list(files),'dll_sha256':manifest['dll_sha256'],
        'python_required':False,'game_exe_included':False,'user_backups_included':False,
        'candidate_gameplay_verified':False,'gui_installer_included':bool(manifest.get('gui_installer')) and not WITHOUT_GUI}
report['local_diagnostic_only']=bool(ARGS.local_diagnostic_candidate)
if combat_dll is not None:report['split_modules']=manifest['split_modules']
receipt=ARGS.report.resolve() if ARGS.report else PROJECT/'build/share_package.json'
assert receipt.is_relative_to((PROJECT/'build').resolve())
receipt.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print(json.dumps({k:report[k] for k in ['release_version','zip','zip_sha256','game_exe_included','user_backups_included']},ensure_ascii=False))
