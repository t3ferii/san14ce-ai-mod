"""Update check of a public release in an isolated game folder: last release -> new release -> removal = original bytes.

  verify_release_update.py <previous version> <new version>     (both dist ZIPs must exist)
Copies only small files from the installed game (never changes it), removes the installed mod there, then runs the packaged manager.
"""
import sys;sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools'))
from pathlib import Path
import hashlib,json,re,shutil,subprocess,tempfile,zipfile
from san14_paths import GAME

P=Path(__file__).resolve().parents[1];old,new=sys.argv[1:3]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
T=Path(tempfile.mkdtemp(prefix='release_update_',dir=P/'build')).resolve();A=T/'AI_TacticsMod'
def state():return json.loads((A/'backup/input_state.json').read_text(encoding='utf-8-sig'))
def data():return {f.name:sha(f) for f in (T/'0002').iterdir()}
def dlls():return {f.name:sha(f) for f in T.glob('*.dll')}
def run(mode):
    r=subprocess.run(['powershell.exe','-NoProfile','-ExecutionPolicy','Bypass','-File',str(A/'관리.ps1'),mode,'-NonInteractive'],cwd=T,capture_output=True,timeout=300)
    assert r.returncode==0,mode+': '+(r.stdout+r.stderr).decode('utf-8','replace')[-600:]
def unpack(version):
    with zipfile.ZipFile(P/'dist'/('SAN14_AI_%s_integrated.zip'%version)) as z:z.extractall(T)
try:
    for d in (T/'0002',A/'backup',A/'build'):d.mkdir(parents=True)
    for f in GAME.iterdir():
        if f.is_file() and f.suffix.lower() in ('.exe','.dll','.txt'):shutil.copy2(f,T/f.name)
    for f in (GAME/'0002').iterdir():
        if f.is_file() and f.name.startswith(('ScreenLayout','KIDSSystemResource','RRPreview','CharacterEditor','MaterialEditor')) and f.stat().st_size<60e6:shutil.copy2(f,T/'0002'/f.name)
    G=GAME/'AI_TacticsMod'
    for d in ('.','backup'):
        for f in (G/d).iterdir():
            if f.is_file():shutil.copy2(f,A/d/f.name)
    for n in set(re.findall(r'(?:local|split)_install_[0-9a-f]{32}',(A/'backup/input_state.json').read_text(encoding='utf-8-sig'))):
        if (G/'backup'/n).is_dir():shutil.copytree(G/'backup'/n,A/'backup'/n)
    for d in ('build/input_package','distribution'):
        if (G/d).is_dir():shutil.copytree(G/d,A/d)
    if state().get('installed'):run('Restore')
    original=(data(),dlls())
    left=[f.name for f in (T/'0002').glob('*.rdb.bin30')]+[f.name for f in (T/'0002').glob('*.rdb') if re.search(rb'@[0-9a-f]+#1e\x00',f.read_bytes())]
    assert not left,'the installed mod did not leave this copy, so it is no original: '+', '.join(left)
    unpack(old);run('Apply');assert state()['release_version']==old
    ini=A/'기능설정.ini';settings=ini.read_bytes()
    unpack(new);ini.write_bytes(settings);run('Apply');assert state()['release_version']==new
    files=json.loads((A/'build/input_package/manifest.json').read_text(encoding='utf-8'))['split_modules']['files']
    assert all(sha(T/n)==h for n,h in files.items()),'installed DLLs differ from the new package'
    # 2026-12-26 (v19.2): the ships are optional groups, a missing index is only skipped. So every bank of the package has to be there now.
    bind=json.loads((A/'build/input_package/duel_motion.json').read_text(encoding='utf-8-sig'))
    assert all(sha(T/'0002'/('%s.rdb.bin%d'%(g['index'],g['bank'])))==g['bank_sha256'] for g in bind['indexes']),'a bank of the package was not installed'
    changed=sorted(n for n,h in data().items() if h!=original[0].get(n))
    run('Restore');assert (data(),dlls())==original,'removal did not restore the original files'
    print(json.dumps({'status':'release_update_verified','from':old,'to':new,'dlls':len(files),'data_changed_while_installed':changed},ensure_ascii=False))
finally:
    assert T.is_relative_to((P/'build').resolve()) and T.name.startswith('release_update_');shutil.rmtree(T)
