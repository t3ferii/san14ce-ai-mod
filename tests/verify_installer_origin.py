"""Runs real installers (old public ones too) through their own update code in an isolated game folder and checks where the new files end up.

  verify_installer_origin.py <new ZIP> [old version ...]      (old ZIPs in dist; default v17.2 v18.8.3 v19.2)
The old EXE runs unchanged as its own process. A test driver (AppDomainManager, loaded by a .config beside the EXE) calls the method behind the
update button with a ZIP that is already in the updates folder, so nothing is downloaded or clicked. Windows open for a few seconds.
report1221-1, user 2026-12-21: the folder the installer was started from must become the new version as a whole, also from an old installer.
ships1226-30, user 2026-12-26: 자료실 is a small server here (the files of build/library). After the update the game folder has the pictures of the features
that are on and 확대전장; one who has them already receives nothing again; an older version leaves no list behind.
"""
import sys;sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools'))
from pathlib import Path
import concurrent.futures,functools,hashlib,http.server,json,os,shutil,subprocess,tempfile,threading,time,zipfile
from san14_paths import GAME
P=Path(__file__).resolve().parents[1];EXE='AI모드_설치관리자.exe';MAN='AI_TacticsMod/build/input_package/manifest.json'
new=Path(sys.argv[1]).resolve();olds=sys.argv[2:] or ['v17.2','v18.8.3','v19.2']
LIB=P/'build/library';LIST='AI_TacticsMod/library.json'
def dist(v):return next(f for f in (d/('SAN14_AI_%s_integrated.zip'%v) for d in (P/'dist',P.parent/'AI_TacticsMod/dist')) if f.exists())
class Shelf(http.server.SimpleHTTPRequestHandler):   # /<case>/<file>: what each case asked for
    asked={}
    def do_GET(self):
        case,name=self.path.strip('/').split('/');Shelf.asked.setdefault(case,[]).append(name);self.path='/'+name;super().do_GET()
    def log_message(self,*a):pass
server=http.server.ThreadingHTTPServer(('127.0.0.1',0),functools.partial(Shelf,directory=str(LIB)));threading.Thread(target=server.serve_forever,daemon=True).start()
DRIVER=r'''
using System;using System.IO;using System.Linq;using System.Reflection;using System.Threading;using System.Windows.Forms;
namespace InstDrive { public class M : AppDomainManager {
  [System.Runtime.InteropServices.DllImport("user32.dll",CharSet=System.Runtime.InteropServices.CharSet.Unicode)] static extern IntPtr FindWindowEx(IntPtr a,IntPtr b,string c,string t);
  [System.Runtime.InteropServices.DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h,out uint p);
  [System.Runtime.InteropServices.DllImport("user32.dll")] static extern IntPtr GetDlgItem(IntPtr h,int id);
  [System.Runtime.InteropServices.DllImport("user32.dll",CharSet=System.Runtime.InteropServices.CharSet.Unicode)] static extern int GetWindowText(IntPtr h,System.Text.StringBuilder s,int n);
  static IntPtr Box(string title) { IntPtr d=IntPtr.Zero; while((d=FindWindowEx(IntPtr.Zero,d,"#32770",title))!=IntPtr.Zero){ uint pid; GetWindowThreadProcessId(d,out pid); if(pid==System.Diagnostics.Process.GetCurrentProcess().Id) return d; } return d; }
  static void Apply(Form f,Type type,string dir,string log) {   // the first install: the button 「설치 / 적용」, up to its last message
    string title=(string)f.Invoke(new Func<string>(()=>f.Text)); type.GetField("packageCopyApproved",B).SetValue(f,true);
    f.BeginInvoke(new Action(()=>type.GetMethod("Run",B).Invoke(f,new object[]{"Apply","설치 / 적용"})));
    for(int i=0;i<300;++i){ Thread.Sleep(200); IntPtr d=Box(title);
      if(i==299){ var box=(Control)type.GetField("log",B).GetValue(f); File.AppendAllText(log,"DRIVER no message, the log says: "+f.Invoke(new Func<string>(()=>box.Text))+"\r\n"); break; }
      if(d==IntPtr.Zero) continue; Thread.Sleep(300);
      var s=new System.Text.StringBuilder(4000); GetWindowText(GetDlgItem(d,0xFFFF),s,4000); File.AppendAllText(log,"BOX "+s.ToString().Replace("\n"," ")+"\r\n"); break; }
    Environment.Exit(0); }
  const BindingFlags B=BindingFlags.Instance|BindingFlags.NonPublic|BindingFlags.Public;
  public override void InitializeNewDomain(AppDomainSetup s) {
    var t=new Thread(Run); t.IsBackground=true; t.Start(); var u=new Thread(Shelf); u.IsBackground=true; u.Start(); }
  static void Shelf() {   // the installer asks our small server, never GitHub (an old one has no Library)
    var url=File.ReadAllText(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"drive_url.txt"));
    for(int i=0;i<4000;++i){ var a=Assembly.GetEntryAssembly(); if(a!=null){ var l=a.GetType("AiTacticsInstaller.Library"); if(l!=null) l.GetField("Url").SetValue(null,url); return; } Thread.Sleep(2); } }
  static void Run() {
    var dir=AppDomain.CurrentDomain.BaseDirectory; var log=Path.Combine(dir,"drive.log");
    try {
      Form f=null;
      for(int i=0;i<200&&f==null;++i){ Thread.Sleep(100); f=Application.OpenForms.Cast<Form>().FirstOrDefault(x=>x.GetType().Name=="MainForm"&&x.Visible); }
      var type=f.GetType(); bool again=Environment.GetCommandLineArgs().Any(a=>a.StartsWith("--updated="));
      File.AppendAllText(log,(again?"REOPENED ":"STARTED ")+Application.ExecutablePath+"\r\n");
      Thread.Sleep(again?6000:1500);   // the reopened installer clears .old and the copy in the game folder
      for(int i=0;again&&i<200&&(bool)type.GetField("busy",B).GetValue(f);++i) Thread.Sleep(100);
      if(again){ f.BeginInvoke(new Action(()=>{ type.GetField("dirty",B).SetValue(f,false); f.Close(); })); return; }
      if(File.ReadAllText(Path.Combine(dir,"drive.txt"))=="APPLY"){ Apply(f,type,dir,log); return; }
      string title=(string)f.Invoke(new Func<string>(()=>f.Text));
      var job=File.ReadAllLines(Path.Combine(dir,"drive.txt")); var rt=type.Assembly.GetType("AiTacticsInstaller.Release"); var r=Activator.CreateInstance(rt);
      rt.GetField("Version").SetValue(r,job[0]); rt.GetField("ZipName").SetValue(r,job[1]); rt.GetField("ZipSha").SetValue(r,job[2]); rt.GetField("ZipUrl").SetValue(r,"about:none");
      Directory.CreateDirectory(Path.GetDirectoryName(job[4])); File.Copy(job[3],job[4],true);   // after the start: an installer clears old ZIPs when it opens
      f.BeginInvoke(new Action(()=>type.GetMethod("StartVersionChange",B).Invoke(f,new[]{r})));
      for(int i=0;i<600;++i){ Thread.Sleep(200); if(f.IsDisposed||f.Disposing) return; if(Box(title)!=IntPtr.Zero){ File.AppendAllText(log,"DRIVER message box\r\n"); Environment.Exit(3); }
        var box=type.GetField("output",B)??type.GetField("log",B); if(box!=null) f.Invoke(new Action(()=>File.WriteAllText(Path.Combine(dir,"drive_out.txt"),((Control)box.GetValue(f)).Text))); }
    } catch(InvalidOperationException){   // the window closed while the driver read it: the installer handed over to the new one
    } catch(Exception e){ File.AppendAllText(log,"DRIVER "+e+"\r\n"); } } } }
'''
CONFIG='''<?xml version="1.0"?><configuration><runtime><appDomainManagerAssembly value="InstDrive, Version=0.0.0.0, Culture=neutral, PublicKeyToken=null"/>
<appDomainManagerType value="InstDrive.M"/></runtime></configuration>'''
def sha(b):return hashlib.sha256(b if isinstance(b,bytes) else b.read_bytes()).hexdigest()
def entries(z):
    with zipfile.ZipFile(z) as f:return {n:f.read(n) for n in f.namelist() if not n.endswith('/')}
def version(z):return json.loads(entries(z)[MAN].decode('utf-8-sig'))['release_version']
def alive(root):
    q="Get-CimInstance Win32_Process | Where-Object {$_.ExecutablePath -like '%s\\*'} | ForEach-Object {$_.ProcessId}"%root   # the whole folder name: the cases run side by side
    return [int(x) for x in subprocess.run(['powershell.exe','-NoProfile','-Command',q],capture_output=True,text=True).stdout.split()]
T=Path(tempfile.mkdtemp(prefix='installer_origin_',dir=P/'build')).resolve()
saved=Path(os.environ['LOCALAPPDATA'])/'AI_TacticsMod/installer_game_folder.txt';remember=saved.read_bytes() if saved.exists() else None
def folders(name,here=False):
    root=T/name;game=root/'game';down=game if here else root/'내려받은 폴더';(game/'0002').mkdir(parents=True);down.mkdir(exist_ok=True)
    for f in GAME.iterdir():
        if f.is_file() and f.name in ('SAN14CE_KO.exe','steam_appid.txt'):shutil.copy2(f,game/f.name)
    for f in (GAME/'0002').iterdir():
        if f.is_file() and f.name.startswith(('ScreenLayout','KIDSSystemResource','RRPreview','CharacterEditor','MaterialEditor')) and f.stat().st_size<60e6:shutil.copy2(f,game/'0002'/f.name)
    shutil.copy2(T/'InstDrive.dll',down);return root,game,down
def fresh(name,online,home='https://github.com/t3ferii/san14ce-ai-mod/releases/download/SAN14_LIBRARY/'):   # ORIGIN_TEST=real: from the 자료실 the players use
    """The first install from the new ZIP. Without a network the mod is installed all the same: only the feature without its pictures is off."""
    root,game,down=folders(name);bad=[]
    with zipfile.ZipFile(new) as z:z.extractall(down)
    (down/(EXE+'.config')).write_text(CONFIG);(down/'drive.txt').write_text('APPLY');(down/'drive_url.txt').write_text(home if name=='first_install_real' else 'http://127.0.0.1:%d/%s/'%(server.server_port if online else 9,name))
    subprocess.Popen([str(down/EXE),str(game)],cwd=down);log=down/'drive.log';end=time.time()+100;out=''
    while time.time()<end and 'BOX' not in out and 'DRIVER' not in out:time.sleep(1);out=log.read_text(encoding='utf-8') if log.exists() else ''
    time.sleep(1)
    for pid in alive(root):subprocess.run(['taskkill','/F','/PID',str(pid)],capture_output=True)
    def ok(c,m):
        if not c:bad.append(m)
    g=game/'AI_TacticsMod';ini=(g/'기능설정.ini').read_text(encoding='utf-16') if (g/'기능설정.ini').exists() else '';shown=json.loads(entries(new)[LIST]);state=g/'backup/input_state.json'
    ok(state.exists() and json.loads(state.read_text(encoding='utf-8-sig')).get('release_version')==version(new) and '마쳤습니다' in out,'installed: '+out[-400:])
    ok('ccz_sprites=%d'%online in ini,'the feature is on only with its pictures');ok((g/'assets/ccz/ccz_units.bin').exists()==online,'pictures')
    ok(len(list((g/'시나리오').glob('*.s14scn')))==(len(shown['scenarios']) if online else 0),'확대전장')
    if 'DRIVER' in out:print(out[-2500:])
    if not online:ok('껐습니다' in out and '받지 못했습니다' in out and not (g/'assets/scenarios/battles/list.txt').exists(),'says what is missing, and asks again next time: '+out[-400:])
    print(json.dumps({'case':name,'failures':bad},ensure_ascii=False),flush=True);return not bad
def scenario(name,start,update,exe=EXE,bare=False,receives=None,here=False):   # receives: the names asked of 자료실 (None = not looked at)
    """start ZIP unpacked in a download folder, update to the update ZIP; returns the checked facts."""
    root,game,down=folders(name,here)   # here: the ZIP was unpacked in the game folder itself and the installer runs there
    with zipfile.ZipFile(start) as z:
        z.extractall(down)
        if bare:z.extractall(game);shutil.rmtree(down/'AI_TacticsMod')
    if bare:(game/EXE).unlink()
    if exe!=EXE:(down/EXE).rename(down/exe)
    (down/'내 메모.txt').write_text('keep',encoding='utf-8')
    if not bare:(down/'AI_TacticsMod/내 파일.txt').write_text('keep',encoding='utf-8')
    v=version(update);u=game/'AI_TacticsMod/updates'/v;tzip=u/'t_integrated.zip'
    (down/(exe+'.config')).write_text(CONFIG);(down/'drive.txt').write_text('\n'.join((v,'t_integrated.zip',sha(update),str(update),str(tzip))),encoding='utf-8');(down/'drive_url.txt').write_text('http://127.0.0.1:%d/%s/'%(server.server_port,name),encoding='utf-8')
    subprocess.Popen([str(down/exe),str(game)],cwd=down)
    log=down/'drive.log';end=time.time()+60;out=''
    while time.time()<end:
        time.sleep(1);out=log.read_text(encoding='utf-8') if log.exists() else ''
        if 'REOPENED' in out or 'DRIVER' in out:break
    time.sleep(4);early=alive(root);time.sleep(5);left=alive(root)
    for pid in left:subprocess.run(['taskkill','/F','/PID',str(pid)],capture_output=True)
    text=(down/'drive_out.txt').read_text(encoding='utf-8') if (down/'drive_out.txt').exists() else ''
    want=entries(update);was=entries(start);bad=[]
    def ok(c,m):
        if not c:bad.append(m)
    ok('REOPENED '+str(down/exe) in out,'the new installer reopened in the download folder: '+out[-300:])
    ok(sha(down/exe)==sha(want[EXE]),'download folder has the new EXE')
    ok(here or not (game/EXE).exists(),'no installer left in the game folder')
    ok(not (down/(exe+'.old')).exists(),'.old removed')
    ok((down/'내 메모.txt').exists(),'user file kept')
    if not bare:
        ok((down/'AI_TacticsMod/내 파일.txt').exists(),'user file in AI_TacticsMod kept')
        for n,b in want.items():
            if n!=EXE and not (here and n.endswith(('기능설정.ini','package_files.txt'))) and not ((down/n).is_file() and (down/n).read_bytes()==b):bad.append('not the new file: '+n)
        for n in was:
            if n not in want and (down/n).exists() and not here:bad.append('old file left: '+n)
            if here and ('/assets/ccz/' in n or n.endswith('.s14scn')) and not ((down/n).is_file() and ((down/n).read_bytes()==was[n] or n in want)):bad.append('lost what was there: '+n)
    state=game/'AI_TacticsMod/backup/input_state.json'
    ok(state.exists() and json.loads(state.read_text(encoding='utf-8-sig')).get('release_version')==v,'the mod in the game folder is the new version')
    ok(not (game/'AI_TacticsMod/updates/installer_origin.txt').exists(),'path record removed')
    g=game/'AI_TacticsMod';asked=set(Shelf.asked.get(name,[]))
    if receives is not None:ok(asked==receives,'asked of 자료실: %s, expected %s'%(sorted(asked),sorted(receives)))
    if LIST in want:
        shown=json.loads(want[LIST]);ok((g/'library.json').read_bytes()==want[LIST],'the list of the new version');folder=g/'시나리오'
        for a in shown['assets']:
            files={'ccz_sprites':('ccz_units.bin','ccz_catalog.bin'),'band_portraits':('band_portraits.bin',)}[a['id']]
            if a['id']=='ccz_sprites' or (bare and 'AI_TacticsMod/assets/ccz/'+files[0] in was):ok([sha(g/'assets/ccz'/x) if (g/'assets/ccz'/x).exists() else '' for x in files]==a['makes'],'pictures: '+a['id'])
        rows=(g/'assets/scenarios/battles/list.txt').read_text(encoding='utf-8').splitlines()[1:];have={r[17:]:r[:16] for r in rows};kept=receives=={'library.json'}   # what the old version gave stays until the player takes the new ones: 자료실 must know each as an old one, or 「새 판」 is not shown
        ok(set(have)=={s['title']+'.s14scn' for s in shown['scenarios']} and all(have[s['title']+'.s14scn'] in ([s['check'],*s['older']] if kept else [s['check']]) for s in shown['scenarios']),'확대전장 are all there, the newest ones or known old ones')
        if kept:ok(have=={r[17:]:r[:16] for r in was['AI_TacticsMod/assets/scenarios/battles/list.txt'].decode('utf-8').splitlines()[1:]},'the ones of the old version stay')
        if 'AI_TacticsMod/assets/scenarios/battles/list.txt' not in was:ok(len(list(folder.glob('*.s14scn')))==len(rows),'and in 시나리오')
    else:ok(not (g/'library.json').exists(),'an older version leaves no list')
    ok(len(early)<2,'the old installer ended');ok(not left,'no process left');print(json.dumps({'case':name,'failures':bad},ensure_ascii=False),flush=True)
    if bad:print(out[-600:],text[-1800:],[f.name for f in down.iterdir()],sep='\n')
    return not bad
try:
    (T/'d.cs').write_text(DRIVER,encoding='utf-8')
    c=subprocess.run([r'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe','/nologo','/target:library','/out:'+str(T/'InstDrive.dll'),str(T/'d.cs')],capture_output=True);assert c.returncode==0,c.stdout.decode('cp949','replace')
    # a later version of the new ZIP, for the in-place update of the new installer itself
    later=T/'later.zip'
    with zipfile.ZipFile(later,'w',zipfile.ZIP_DEFLATED,compresslevel=1) as z:
        for n,b in entries(new).items():
            if n==MAN:m=json.loads(b.decode('utf-8-sig'));m['release_version']='v99.9';b=json.dumps(m,ensure_ascii=False,indent=2).encode('utf-8')
            z.writestr(n,b+(b'\0'*16 if n==EXE else b''))
    if os.environ.get('ORIGIN_TEST')=='real':sys.exit(0 if fresh('first_install_real',True) else 1)
    if os.environ.get('ORIGIN_TEST')=='one':sys.exit(0 if scenario('from_'+olds[0],dist(olds[0]),new) else 1)
    shown=json.loads(entries(new)[LIST]);every={'library.json'}|{s['file'] for s in shown['scenarios']}|{a['file'] for a in shown['assets'] if a['id']=='ccz_sprites'};last=entries(dist(olds[-1]))
    had='AI_TacticsMod/assets/scenarios/battles/list.txt' in last   # the last old version carried 확대전장: its user has everything
    cases=[dict(name='from_'+v,start=dist(v),update=new,receives=every) for v in olds]
    cases.append(dict(name='renamed_exe',start=dist(olds[0]),update=new,exe='설치 (1).exe'))
    cases.append(dict(name='exe_only',start=dist(olds[-1]),update=new,bare=True,receives={'library.json'} if had else None))
    if had:cases.append(dict(name='in_game_folder',start=dist(olds[-1]),update=new,here=True,receives={'library.json'}))
    cases.append(dict(name='new_in_place',start=new,update=later,receives=every))
    if had:cases.append(dict(name='back_to_old',start=new,update=dist(olds[-1]),bare=True))
    only=os.environ.get('ORIGIN_TEST','')   # a case's name: only that one
    if only.startswith('fresh') or any(c['name']==only for c in cases):cases=[c for c in cases if c['name']==only]
    with concurrent.futures.ThreadPoolExecutor(3) as pool:   # each case has its own folder and process
        jobs=([] if cases and cases[0]['name']==only else [pool.submit(fresh,'first_install',True),pool.submit(fresh,'first_install_offline',False)])+[pool.submit(scenario,**c) for c in cases];good=[j.result() for j in jobs]
    print(json.dumps({'status':'installer_origin_verified' if all(good) else 'failed','cases':len(good),'old':olds,'clicked':False}));sys.exit(0 if all(good) else 1)
finally:
    if remember is not None:saved.write_bytes(remember)
    assert T.is_relative_to(P/'build') and T.name.startswith('installer_origin_')
    if '--keep' not in os.environ.get('ORIGIN_TEST',''):shutil.rmtree(T,ignore_errors=True)
