"""Runs real installers (old public ones too) through their own update code in an isolated game folder and checks where the new files end up.

  verify_installer_origin.py <new ZIP> [old version ...]      (old ZIPs in dist; default v17.2 v18.8.3)
The old EXE runs unchanged as its own process. A test driver (AppDomainManager, loaded by a .config beside the EXE) calls the method behind the
update button with a ZIP that is already in the updates folder, so nothing is downloaded or clicked. Windows open for a few seconds.
report1221-1, user 2026-12-21: the folder the installer was started from must become the new version as a whole, also from an old installer.
"""
import sys;sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools'))
from pathlib import Path
import hashlib,json,os,shutil,subprocess,tempfile,time,zipfile
from san14_paths import GAME
P=Path(__file__).resolve().parents[1];EXE='AI모드_설치관리자.exe';MAN='AI_TacticsMod/build/input_package/manifest.json'
new=Path(sys.argv[1]).resolve();olds=sys.argv[2:] or ['v17.2','v18.8.3']
DRIVER=r'''
using System;using System.IO;using System.Linq;using System.Reflection;using System.Threading;using System.Windows.Forms;
namespace InstDrive { public class M : AppDomainManager {
  [System.Runtime.InteropServices.DllImport("user32.dll",CharSet=System.Runtime.InteropServices.CharSet.Unicode)] static extern IntPtr FindWindowEx(IntPtr a,IntPtr b,string c,string t);
  [System.Runtime.InteropServices.DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h,out uint p);
  const BindingFlags B=BindingFlags.Instance|BindingFlags.NonPublic|BindingFlags.Public;
  public override void InitializeNewDomain(AppDomainSetup s) {
    var t=new Thread(Run); t.IsBackground=true; t.Start(); }
  static void Run() {
    var dir=AppDomain.CurrentDomain.BaseDirectory; var log=Path.Combine(dir,"drive.log");
    try {
      Form f=null;
      for(int i=0;i<200&&f==null;++i){ Thread.Sleep(100); f=Application.OpenForms.Cast<Form>().FirstOrDefault(x=>x.GetType().Name=="MainForm"&&x.Visible); }
      var type=f.GetType(); bool again=Environment.GetCommandLineArgs().Any(a=>a.StartsWith("--updated="));
      File.AppendAllText(log,(again?"REOPENED ":"STARTED ")+Application.ExecutablePath+"\r\n");
      Thread.Sleep(again?6000:1500);   // the reopened installer clears .old and the copy in the game folder
      if(again){ f.BeginInvoke(new Action(()=>{ type.GetField("dirty",B).SetValue(f,false); f.Close(); })); return; }
      string title=(string)f.Invoke(new Func<string>(()=>f.Text));
      var job=File.ReadAllLines(Path.Combine(dir,"drive.txt")); var rt=type.Assembly.GetType("AiTacticsInstaller.Release"); var r=Activator.CreateInstance(rt);
      rt.GetField("Version").SetValue(r,job[0]); rt.GetField("ZipName").SetValue(r,job[1]); rt.GetField("ZipSha").SetValue(r,job[2]); rt.GetField("ZipUrl").SetValue(r,"about:none");
      Directory.CreateDirectory(Path.GetDirectoryName(job[4])); File.Copy(job[3],job[4],true);   // after the start: an installer clears old ZIPs when it opens
      f.BeginInvoke(new Action(()=>type.GetMethod("StartVersionChange",B).Invoke(f,new[]{r})));
      for(int i=0;i<600;++i){ Thread.Sleep(200); if(f.IsDisposed||f.Disposing) return; IntPtr d=FindWindowEx(IntPtr.Zero,IntPtr.Zero,"#32770",title);
        uint pid=0; if(d!=IntPtr.Zero) GetWindowThreadProcessId(d,out pid);
        if(pid==System.Diagnostics.Process.GetCurrentProcess().Id){ File.AppendAllText(log,"DRIVER message box\r\n"); Environment.Exit(3); }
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
    q="Get-CimInstance Win32_Process | Where-Object {$_.ExecutablePath -like '%s*'} | ForEach-Object {$_.ProcessId}"%root
    return [int(x) for x in subprocess.run(['powershell.exe','-NoProfile','-Command',q],capture_output=True,text=True).stdout.split()]
T=Path(tempfile.mkdtemp(prefix='installer_origin_',dir=P/'build')).resolve()
saved=Path(os.environ['LOCALAPPDATA'])/'AI_TacticsMod/installer_game_folder.txt';remember=saved.read_bytes() if saved.exists() else None
def scenario(name,start,update,exe=EXE,bare=False):
    """start ZIP unpacked in a download folder, update to the update ZIP; returns the checked facts."""
    root=T/name;game=root/'game';down=root/'내려받은 폴더';(game/'0002').mkdir(parents=True);down.mkdir()
    for f in GAME.iterdir():
        if f.is_file() and f.name in ('SAN14CE_KO.exe','steam_appid.txt'):shutil.copy2(f,game/f.name)
    for f in (GAME/'0002').iterdir():
        if f.is_file() and f.name.startswith(('ScreenLayout','KIDSSystemResource','RRPreview')) and f.stat().st_size<60e6:shutil.copy2(f,game/'0002'/f.name)
    with zipfile.ZipFile(start) as z:
        z.extractall(down)
        if bare:z.extractall(game);shutil.rmtree(down/'AI_TacticsMod')
    if bare:(game/EXE).unlink()
    if exe!=EXE:(down/EXE).rename(down/exe)
    (down/'내 메모.txt').write_text('keep',encoding='utf-8')
    if not bare:(down/'AI_TacticsMod/내 파일.txt').write_text('keep',encoding='utf-8')
    v=version(update);u=game/'AI_TacticsMod/updates'/v;tzip=u/'t_integrated.zip'
    shutil.copy2(T/'InstDrive.dll',down);(down/(exe+'.config')).write_text(CONFIG);(down/'drive.txt').write_text('\n'.join((v,'t_integrated.zip',sha(update),str(update),str(tzip))),encoding='utf-8')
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
    ok(not (game/EXE).exists(),'no installer left in the game folder')
    ok(not (down/(exe+'.old')).exists(),'.old removed')
    ok((down/'내 메모.txt').exists(),'user file kept')
    if not bare:
        ok((down/'AI_TacticsMod/내 파일.txt').exists(),'user file in AI_TacticsMod kept')
        for n,b in want.items():
            if n!=EXE and not ((down/n).is_file() and (down/n).read_bytes()==b):bad.append('not the new file: '+n)
        for n in was:
            if n not in want and (down/n).exists():bad.append('old file left: '+n)
    state=game/'AI_TacticsMod/backup/input_state.json'
    ok(state.exists() and json.loads(state.read_text(encoding='utf-8-sig')).get('release_version')==v,'the mod in the game folder is the new version')
    ok(not (game/'AI_TacticsMod/updates/installer_origin.txt').exists(),'path record removed')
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
    if os.environ.get('ORIGIN_TEST')=='one':sys.exit(0 if scenario('from_'+olds[0],P/'dist'/('SAN14_AI_%s_integrated.zip'%olds[0]),new) else 1)
    good=[scenario('from_'+v,P/'dist'/('SAN14_AI_%s_integrated.zip'%v),new) for v in olds]
    good.append(scenario('renamed_exe',P/'dist'/('SAN14_AI_%s_integrated.zip'%olds[0]),new,exe='설치 (1).exe'))
    good.append(scenario('exe_only',P/'dist'/('SAN14_AI_%s_integrated.zip'%olds[-1]),new,bare=True))
    good.append(scenario('new_in_place',new,later))
    print(json.dumps({'status':'installer_origin_verified' if all(good) else 'failed','cases':len(good),'old':olds,'clicked':False}));sys.exit(0 if all(good) else 1)
finally:
    if remember is not None:saved.write_bytes(remember)
    assert T.is_relative_to(P/'build') and T.name.startswith('installer_origin_')
    if '--keep' not in os.environ.get('ORIGIN_TEST',''):shutil.rmtree(T,ignore_errors=True)
