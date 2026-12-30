"""Shared rollback transaction tests in a fresh fake game folder only."""
from pathlib import Path
import hashlib
import json
import shutil
import sys
import tempfile
from types import SimpleNamespace

P=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(P/'tools'))
import install_local as m
sha=lambda b:hashlib.sha256(b).hexdigest()
root=Path(tempfile.mkdtemp(prefix='rollback_fixture_',dir=P/'build/development')).resolve()
assert root.is_relative_to((P/'build/development').resolve())
checks=0
def check(ok):
    global checks
    assert ok
    checks+=1
def save(p,v):p.parent.mkdir(parents=True,exist_ok=True);p.write_text(json.dumps(v),encoding='utf-8')
def write(p,b):p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
def case(index):
    g=root/str(index);p=g/'AI_TacticsMod';backup=p/'backup/base'
    before={'dinput8.dll':b'loader','SAN14_CombatAI.dll':b'combat','SAN14_Convenience.dll':b'old convenience'}
    after=dict(before);after['SAN14_Convenience.dll']=b'new convenience'
    for n,b in after.items():write(g/n,b);write(p/'build/input_package'/n,b)
    for n,b in before.items():write(backup/'files'/n,b)
    old={'release_version':'old','split_modules':{'files':{n:sha(b) for n,b in before.items()}},'gui_installer':{'file':'gui.exe'}}
    new=dict(old,release_version='new',split_modules={'files':{n:sha(b) for n,b in after.items()}})
    restore={'AI_TacticsMod/build/input_package/'+n:b for n,b in before.items()}
    restore['AI_TacticsMod/build/input_package/manifest.json']=json.dumps(old).encode()
    restore['AI_TacticsMod/backup/input_state.json']=json.dumps({'release_version':'old','installed':True}).encode()
    restore['SAN14_Convenience.dll']=before['SAN14_Convenience.dll']
    for n,b in restore.items():write(backup/'files'/n,b)
    hashes={n:sha(b) for n,b in restore.items()};hashes.update({n:sha(b) for n,b in before.items()})
    save(p/'build/input_package/manifest.json',new);save(p/'backup/input_state.json',{'release_version':'new','installed':True})
    save(p/'build/new_installation.json',{'status':'installed_and_verified','installed':True,'version':'new','baseline_version':'old',
         'modules':['convenience'],'gui':False,'layout':None,'files':{n:sha(b) for n,b in after.items()},
         'before_hashes':hashes,'stage_backup':str(backup)})
    write(g/'SAN14CE_KO.exe',b'fixture original exe')
    write(p/'기능설정.ini',b'[groups]\nconvenience=1\n[diagnostics]\nenabled=1\n')
    m.P=p;m.G=g;m.RT=p;m.ORIGINAL_SHA=sha(b'fixture original exe');m.no_game=lambda:None
    return g,p,backup

# s57: the packages and the retired DLLs never share a name. SAN14F_modpack.dll is installed, SAN14_ModPack.dll is removed.
check(m.NAMES['modpack']=='SAN14F_modpack.dll' and m.EXPORTS['modpack']==['SAN14FeatureDescribe'] and 'modpack' not in m.RETIRED)
check(m.RETIRED_NAMES>={'SAN14_ModPack.dll','SAN14_Multiplay.dll'} and not m.RETIRED_NAMES&set(m.PACKAGES.values()))
# edui1228-5: a retired feature DLL has no source any more, and the installer retires the same ones (tests/verify_retired_packages.ps1 runs the installer)
check(all(n.startswith('SAN14F_') and not (P/'src'/('package_'+n[7:-4]+'.cpp')).exists() for n in m.RETIRED_NAMES-{'SAN14_ModPack.dll','SAN14_Multiplay.dll'}))
check(len(set(m.NAMES.values()))==len(m.NAMES) and set(m.PACKAGES)<=set(m.NAMES))
try:
    g,p,b=case(1);settings=(p/'기능설정.ini').read_bytes()
    m.rollback(SimpleNamespace(version='new'))
    check((g/'SAN14_Convenience.dll').read_bytes()==b'old convenience')
    check((g/'SAN14_CombatAI.dll').read_bytes()==b'combat' and (g/'dinput8.dll').read_bytes()==b'loader')
    check((p/'기능설정.ini').read_bytes()==settings)
    check(m.read(p/'build/input_package/manifest.json')['release_version']=='old')
    check(m.read(p/'build/new_installation.json')['status']=='rolled_back_user_report')
    g,p,b=case(2);write(b/'files/SAN14_Convenience.dll',b'corrupt backup')
    try:m.rollback(SimpleNamespace(version='new'));raise RuntimeError('corrupt backup accepted')
    except AssertionError:pass
    check((g/'SAN14_Convenience.dll').read_bytes()==b'new convenience')
    g,p,b=case(3);write(g/'SAN14_CombatAI.dll',b'other session')
    try:m.rollback(SimpleNamespace(version='new'));raise RuntimeError('concurrent update accepted')
    except AssertionError:pass
    check((g/'SAN14_Convenience.dll').read_bytes()==b'new convenience')
    g,p,b=case(4);snapshot={q.relative_to(g):q.read_bytes() for q in g.rglob('*') if q.is_file()}
    real=m.atomic_write;calls=0
    def failing(path,data):
        global calls
        calls+=1
        if calls==3:raise OSError('injected interrupted write')
        real(path,data)
    m.atomic_write=failing
    try:m.rollback(SimpleNamespace(version='new'));raise RuntimeError('injected failure ignored')
    except OSError:pass
    finally:m.atomic_write=real
    check(all((g/n).read_bytes()==data for n,data in snapshot.items()))
    # User 2026-10-26: a live unchanged installer blocked the old exception
    # rollback, leaving old runtime DLLs paired with new Apply metadata.
    def interrupted(index):
        g,p,b=case(index);stage=p/'build/staged_new';shutil.copytree(p/'build/input_package',stage)
        proof=m.read(p/'build/new_installation.json');proof.update(status='prepared',stage=str(stage))
        write(g/'gui.exe',b'unchanged GUI');write(b/'files/gui.exe',b'unchanged GUI');proof['before_hashes']['gui.exe']=sha(b'unchanged GUI')
        save(p/'build/new_installation.json',proof)
        return g,p,b
    g,p,b=interrupted(5);write(g/'SAN14_Convenience.dll',b'old convenience')
    user_settings=(p/'기능설정.ini').read_bytes();real=m.atomic_write
    def gui_locked(path,data):
        if path==g/'gui.exe':raise PermissionError('unchanged GUI is in use')
        real(path,data)
    m.atomic_write=gui_locked
    try:m.rollback(SimpleNamespace(version='new'))
    finally:m.atomic_write=real
    check(m.read(p/'build/input_package/manifest.json')['release_version']=='old')
    check((p/'build/input_package/SAN14_Convenience.dll').read_bytes()==b'old convenience')
    check((p/'기능설정.ini').read_bytes()==user_settings and (g/'gui.exe').read_bytes()==b'unchanged GUI')
    check(m.read(p/'build/new_installation.json')['status']=='rolled_back_prepared_install')
    g,p,b=interrupted(6);write(g/'SAN14_CombatAI.dll',b'other session')
    try:m.rollback(SimpleNamespace(version='new'));raise RuntimeError('prepared recovery overwrote another session')
    except AssertionError:pass
    check((g/'SAN14_Convenience.dll').read_bytes()==b'new convenience')
    g,p,b=interrupted(7);write(b/'files/SAN14_Convenience.dll',b'bad backup')
    try:m.rollback(SimpleNamespace(version='new'));raise RuntimeError('prepared recovery accepted bad backup')
    except AssertionError:pass
    check((g/'SAN14_Convenience.dll').read_bytes()==b'new convenience')
    g,p,b=interrupted(8);write(p/'build/input_package/SAN14_Convenience.dll',b'unrecognized package')
    try:m.rollback(SimpleNamespace(version='new'));raise RuntimeError('prepared recovery overwrote unknown package')
    except AssertionError:pass
    check((g/'SAN14_Convenience.dll').read_bytes()==b'new convenience')
    # 2026-12-04: a fresh install over an installer-removed record (SplitManage Restore writes release_version null): the user rollback
    # brings that record back; a proof without its state_version is refused (the record must match the proof).
    def removed(index,state_version):
        g,p,b=case(index);rec=json.dumps({'release_version':None,'installed':False}).encode()
        write(b/'files/AI_TacticsMod/backup/input_state.json',rec)
        proof=m.read(p/'build/new_installation.json');proof['before_hashes']['AI_TacticsMod/backup/input_state.json']=sha(rec)
        if state_version!='absent':proof['state_version']=state_version
        save(p/'build/new_installation.json',proof)
        return g,p,b
    g,p,b=removed(9,None);m.rollback(SimpleNamespace(version='new'))
    check(m.read(p/'backup/input_state.json')['release_version'] is None and (g/'SAN14_Convenience.dll').read_bytes()==b'old convenience')
    check(m.read(p/'build/new_installation.json')['status']=='rolled_back_user_report')
    g,p,b=removed(10,'absent')
    try:m.rollback(SimpleNamespace(version='new'));raise RuntimeError('removed record accepted without state_version')
    except AssertionError:pass
    check((g/'SAN14_Convenience.dll').read_bytes()==b'new convenience')
    # 2026-12-26 (ships1226): the motion/ship bind. An index the install changed goes back, a bank it added goes away; a failed rollback keeps both.
    def bound(index):
        g,p,b=case(index);proof=m.read(p/'build/new_installation.json')
        write(g/'0002/CharacterEditor.rdb',b'index with ours');write(g/'0002/CharacterEditor.rdb.bin30',b'ships');write(b/'files/0002/CharacterEditor.rdb',b'index before')
        proof['motion_before']={'0002/CharacterEditor.rdb':sha(b'index before'),'0002/CharacterEditor.rdb.bin30':None};save(p/'build/new_installation.json',proof)
        return g,p,b
    g,p,b=bound(20);m.rollback(SimpleNamespace(version='new'))
    check((g/'0002/CharacterEditor.rdb').read_bytes()==b'index before' and not (g/'0002/CharacterEditor.rdb.bin30').exists())
    g,p,b=bound(21);write(p/'backup/base/files/AI_TacticsMod/build/input_package/SAN14_CombatAI.dll',b'combat');real=m.atomic_write
    def late(path,data):
        real(path,data)
        if path.name=='CharacterEditor.rdb' and data==b'index before':raise OSError('injected after the index')
    m.atomic_write=late
    try:m.rollback(SimpleNamespace(version='new'));raise RuntimeError('injected failure ignored')
    except OSError:pass
    finally:m.atomic_write=real
    check((g/'0002/CharacterEditor.rdb').read_bytes()==b'index with ours' and (g/'0002/CharacterEditor.rdb.bin30').read_bytes()==b'ships')
    # what is really in the game after Apply: our bank and every entry of ours
    import base64,struct
    entry=lambda ktid,tail:b'IDRK0000'+struct.pack('<I',44)+bytes(24)+struct.pack('<I',ktid)+tail
    rdb=lambda es:b'_DRK0000'+struct.pack('<III',20,0,len(es))+b''.join(es)
    g=root/'22';stage=g/'stage';ours=entry(7,b'ours')
    save(stage/'duel_motion.json',{'format':2,'indexes':[{'index':'CharacterEditor','bank':30,'bank_sha256':sha(b'bank'),'records':[{'ktid':7,'patched_entry':base64.b64encode(ours).decode()}]}]})
    groups=m.motion_groups(stage);check(m.motion_files(groups)==['0002/CharacterEditor.rdb','0002/CharacterEditor.rdb.bin30'] and m.motion_groups(g)==[])
    write(g/'0002/CharacterEditor.rdb',rdb([entry(5,b'game'),ours]));check(m.motion_state(g,groups)=={'CharacterEditor':False})
    write(g/'0002/CharacterEditor.rdb.bin30',b'bank');check(m.motion_state(g,groups)=={'CharacterEditor':True})
    write(g/'0002/CharacterEditor.rdb',rdb([entry(5,b'game')]));check(m.motion_state(g,groups)=={'CharacterEditor':False})
    # edui1228-5: a DLL this install retired. Its Apply took the file, the package's copy and the load_list.ini line; the user's rollback brings all three back.
    def retired(index,name):
        g,p,b=case(index);proof=m.read(p/'build/new_installation.json');was=b'[packages]\r\n'+name.encode()+b'=1\r\n';dll=b'retired '+name.encode()
        old=m.read(b/'files/AI_TacticsMod/build/input_package/manifest.json');old['split_modules']['files'][name]=sha(dll);old=json.dumps(old).encode()
        for rel,data in {name:dll,'AI_TacticsMod/build/input_package/'+name:dll,m.LOAD_LIST:was,'AI_TacticsMod/build/input_package/manifest.json':old}.items():
            write(b/'files'/rel,data);proof['before_hashes'][rel]=sha(data)
        write(g/m.LOAD_LIST,b'[packages]\r\n');save(p/'build/new_installation.json',proof)
        return g,p,was,dll
    for at,name in enumerate(sorted(m.RETIRED_NAMES)):
        g,p,was,dll=retired(30+at*2,name);m.rollback(SimpleNamespace(version='new'))
        check((g/name).read_bytes()==dll and (p/'build/input_package'/name).read_bytes()==dll and (g/m.LOAD_LIST).read_bytes()==was)
        g,p,was,dll=retired(31+at*2,name);real=m.atomic_write
        def after(path,data):
            real(path,data)
            if path==g/name:raise OSError('injected after the retired DLL')
        m.atomic_write=after
        try:m.rollback(SimpleNamespace(version='new'));raise RuntimeError('injected failure ignored')
        except OSError:pass
        finally:m.atomic_write=real
        check(not (g/name).exists() and not (p/'build/input_package'/name).exists() and (g/m.LOAD_LIST).read_bytes()==b'[packages]\r\n')
    # layout-sep 2026-12-11: dev checkout outside the game folder (P != RT); the rollback still restores the game and the runtime folder.
    g,p,b=case(11);dev=root/'dev11'/'AI_TacticsMod';(dev/'build').mkdir(parents=True)
    shutil.move(str(p/'build/new_installation.json'),str(dev/'build/new_installation.json'));m.P=dev
    m.rollback(SimpleNamespace(version='new'))
    check((g/'SAN14_Convenience.dll').read_bytes()==b'old convenience' and m.read(p/'build/input_package/manifest.json')['release_version']=='old')
    check(m.read(dev/'build/new_installation.json')['status']=='rolled_back_user_report' and not (p/'build/new_installation.json').exists())
    # 2026-12-11: game reinstalled from Steam, runtime folder empty -> bootstrap_runtime refills it from the dev copy, never overwrites.
    g=root/'12';rt=g/'AI_TacticsMod';rt.mkdir(parents=True);src=root/'dev12'/'AI_TacticsMod'
    write(src/'build/input_package/manifest.json',b'{}');write(src/'assets/ccz/ccz_units.bin',b'u');write(src/'data/merit/x.meritbond',b'm')
    write(src/'data/ai_trace/big.log',b'log');write(src/'data/unified_personnel.ini',b'i');write(src/'기능설정.ini',b'user ini')
    write(rt/'diagnostics.ini',b'keep');write(src/'diagnostics.ini',b'dev')
    m.G=g;m.RT=rt
    check(m.bootstrap_runtime(src) is True and m.read(rt/'backup/input_state.json')=={'installed':False,'installed_sha256':None,'previous_sha256':None,'exe_unchanged':True,'modules':{},'release_version':None,'install_backup':None})
    check((rt/'기능설정.ini').read_bytes()==b'user ini' and (rt/'assets/ccz/ccz_units.bin').exists() and (rt/'data/merit/x.meritbond').exists() and (rt/'data/unified_personnel.ini').exists())
    check(not (rt/'data/ai_trace').exists() and (rt/'diagnostics.ini').read_bytes()==b'keep' and m.bootstrap_runtime(src) is False)
    # 2026-12-16 (refactor1214-57): the "modules to install" list compares code. A relink moves the link times and the PDB record only.
    def dll(time=1,age=1,code=7,data=9,checksum=0):
        b=bytearray(0x600); put=lambda at,v:b.__setitem__(slice(at,at+4),v.to_bytes(4,'little'))
        b[:2]=b'MZ';put(0x3C,0x80);b[0x80:0x84]=b'PE\0\0';b[0x86]=2;b[0x94]=240;opt=0x98;put(0x88,time);put(opt+64,checksum)
        for at,(va,raw) in zip((opt+240,opt+280),((0x1000,0x200),(0x2000,0x400))):put(at+12,va);put(at+16,0x200);put(at+20,raw)
        put(opt+112,0x2000);put(opt+116,40);put(opt+160,0x2040);put(opt+164,56)          # export table, two debug rows
        put(0x404,time);put(0x444,time);put(0x44C,2);put(0x450,32);put(0x458,0x500);put(0x460,time);put(0x468,12)
        b[0x500:0x504]=b'RSDS';put(0x514,age);b[0x200]=code;b[0x5F0]=data
        return bytes(b)
    base=m.code_sha(dll())
    check(base==m.code_sha(dll(time=0x6A5B04,age=31,checksum=5)) and base!=m.code_sha(dll(code=8)) and base!=m.code_sha(dll(data=8)))
    check(m.code_sha(b'loader')==sha(b'loader'))
    m.DIAG=root/'built';m.G=root/'installed'
    write(m.DIAG/'SAN14_CombatAI.dll',dll(time=2,age=2));write(m.G/'SAN14_CombatAI.dll',dll())
    write(m.DIAG/'SAN14_CCZ.dll',dll(code=8));write(m.G/'SAN14_CCZ.dll',dll());write(m.DIAG/'SAN14_Host.dll',dll())
    write(m.DIAG/m.NAMES['retired-modpack'],dll())
    check(sorted(m.changed_modules())==['ccz','host'])
    # 2026-12-17: the newest 15 install backups of each kind stay, plus the one the current install record names.
    rt=root/'prune/AI_TacticsMod';bk=rt/'backup';name=lambda kind,i:'%s_install_%032x'%(kind,i)
    for i in range(20):
        for kind in ('local','split'):write(bk/name(kind,i)/'files/a.dll',b'x')
    write(bk/name('local',12)/'files/AI_TacticsMod/backup/input_state.json',json.dumps({'install_backup':'C:\\g\\backup\\'+name('split',1)}).encode())
    save(bk/'input_state.json',{'install_backup':'C:\\g\\backup\\'+name('split',3)})
    for other in ('keep_me','split_restore_'+'0'*32,'local_install_short'):write(bk/other/'a',b'x')
    write(bk/name('local',99),b'a file, not a folder')
    want={name('local',i) for i in range(5)}|{name('split',i) for i in (0,1,2,4)}
    kept,old=m.prune_backups(bk);check(set(old)==want and all((bk/n).is_dir() for n in want))
    m.prune_backups(bk,apply=True);left={q.name for q in bk.iterdir()}
    check(not want&left and len(left)==40-9+1+3+1 and {'keep_me','local_install_short','split_restore_'+'0'*32}<=left)
    check(m.prune_backups(bk,apply=True)[1]==[])
    check(set(m.prune_backups(bk,0)[0])=={name('split',3)})
    try:m.prune_backups(root/'prune',apply=True);check(False)
    except AssertionError as e:check('Not an install backup folder' in str(e))
    print(json.dumps({'status':'local_install_rollback_fixture_passed','checks':checks,'real_game_touched':False}))
finally:
    assert root.is_relative_to((P/'build/development').resolve()) and root.name.startswith('rollback_fixture_')
    shutil.rmtree(root)
