"""Watch one run of the game from outside, reading only (map1223-55, user 「메모리 감시기로 너도 감시해서 읽을 수 있게해줘」).

  uv run --no-project python -X utf8 tools/watch_game.py [--minutes 90]
  uv run --no-project python -X utf8 tools/watch_game.py --compare a.bin b.bin     two kept maps: cells whose terrain or trees differ
  uv run --no-project python -X utf8 tools/watch_game.py --judge <folder>          judge a run that was watched before

Start it before the game: it waits for SAN14CE_KO.exe and ends with it. It opens the process for query + read (0x410), nothing else: no write,
no call into the game, no input. Written to build/development/game_watch/<time>/:
  watch.jsonl   every second: CPU % (100 = one core), memory, the rest of the PC (busy %, free memory, who uses it), and what changed (another world, terrain cells, tree cells)
  log.txt       the mod log's lines about loads, terrain, trees and the editor, as they come
  map_NN.bin    the terrain of every cell and the tree map (zlib), each time they stand still after a change
  (the numbers of 게임확인_v19.1부터.md are judged beside it by game_check.py; the page to look at is C:/SAN14Dev/게임확인_지금.html)
  verdict.txt   what is wrong or worth a look, judged from the three above when the game ends (user 2026-12-23 「잘작동하는지 내가 눈으로 일일히
                다 못보니까」); a new problem is also printed while the game runs
"""
import argparse,ctypes as C,datetime,json,re,struct,sys,threading,time,zlib
from ctypes import wintypes as W
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from army_option_probe import k,PE32,ME
import san14_paths,game_check
P=Path(__file__).resolve().parents[1]
ROOT=0x2780F60;HEX_TABLE,HEX_COUNT,TERRAIN=0xE270,48400,0x10   # world -> cell pointers; the byte of its terrain
TREES_VT,RES_VT=0x1697930,0x16955C0;TREE_MAP=1024*1024   # native_terrain_trees.inl resource(): S -> +70D0 R -> +58 map
WORDS=('ship_reach_three','ambush_load_late','save_limits','helm_castles','duel_manual_begin','duel_multi_entry','duel_cam_start','auto_reward_turn','adjacency_ramp','facing_','terrain_','scenario_editor','extra_traits','extra_tactics','load_host','perf_spike','layout_p4_screen','exception','tree','start_backdrop','small_map','foam_destroy','group_board','encircle','mediation_','_failed','mismatch')
ORIGINAL_SCENERY=0x786B19EB   # crc32 of the shipped cells of the hundred scenic places
ORIGINAL_SCENIC_LOOKS=0xAA02B351   # and of name/reading/model/picture of each, joined with |
ORIGINAL=P/'build/development/game_watch/original.bin'   # the shipped map, kept from a run (game data: never in the repository)
COMBAT_WORDS=('mission_route_share','helm_castles','helm_launch','helm_target','helm_no_target','helm_stuck_return','helm_departed','helm_ring_departed','helm_failed','departure_garrison','retake_departed','retake_guard_departed','retake_done_return','retake_no_work','tactic_roll army=999 ')   # the combat log's own _failed lines are routine; 999 = a tactic outside the original's 200 (256..1255), the others are thousands of lines a run
def heard(line,combat):return any(w in line for w in (COMBAT_WORDS if combat else WORDS))
class MEM(C.Structure):
    _fields_=[('cb',W.DWORD),('faults',W.DWORD)]+[(n,C.c_size_t) for n in ('peak','work','a','b','c','d','page','peak_page')]
class MBI(C.Structure):
    _fields_=[('base',C.c_uint64),('alloc',C.c_uint64),('prot0',W.DWORD),('part',W.DWORD),('size',C.c_uint64),('state',W.DWORD),('prot',W.DWORD),('type',W.DWORD),('pad',W.DWORD)]
k.K32GetProcessMemoryInfo.argtypes=[W.HANDLE,C.c_void_p,W.DWORD];k.VirtualQueryEx.argtypes=[W.HANDLE,C.c_uint64,C.c_void_p,C.c_size_t];k.VirtualQueryEx.restype=C.c_size_t
k.GetProcessTimes.argtypes=[W.HANDLE]+[C.c_void_p]*4;k.GetExitCodeProcess.argtypes=[W.HANDLE,C.c_void_p]
def find():
    s=W.HANDLE(k.CreateToolhelp32Snapshot(2,0));e=PE32();e.dwSize=C.sizeof(e);ok=k.Process32FirstW(s,C.byref(e));pid=0
    while ok and not pid:
        if e.szExeFile.lower()=='san14ce_ko.exe':pid=e.th32ProcessID
        ok=k.Process32NextW(s,C.byref(e))
    k.CloseHandle(s);return pid
def image(pid):
    s=W.HANDLE(k.CreateToolhelp32Snapshot(0x18,pid));e=ME();e.dwSize=C.sizeof(e);ok=k.Module32FirstW(s,C.byref(e));base=0
    while ok and not base:
        if e.szModule.lower()=='san14ce_ko.exe':base=e.modBaseAddr
        ok=k.Module32NextW(s,C.byref(e))
    k.CloseHandle(s);return base
class STATUS(C.Structure):
    _fields_=[('cb',W.DWORD),('load',W.DWORD)]+[(n,C.c_uint64) for n in ('all','free','page','page_free','virt','virt_free','ext')]
class Others:
    """What else the PC does each second (user 2026-12-24 「다른 cpu 사용량 부족인줄알았는데」): a stall with the game idle is a wait, and this says beside whom."""
    def __init__(self,game):self.game=game;self.last={};self.sys=None;self.clock=time.monotonic();self.row()
    def row(self):
        now=time.monotonic();span=max(now-self.clock,0.01);self.clock=now;t=[C.c_uint64() for _ in range(3)];k.GetSystemTimes(*[C.byref(x) for x in t]);idle,all_=t[0].value,t[1].value+t[2].value
        old,self.sys=self.sys,(idle,all_);m=STATUS();m.cb=C.sizeof(m);k.GlobalMemoryStatusEx(C.byref(m));seen={};use={};disk=0
        s=W.HANDLE(k.CreateToolhelp32Snapshot(2,0));e=PE32();e.dwSize=C.sizeof(e);ok=k.Process32FirstW(s,C.byref(e))
        while ok:
            pid,name=e.th32ProcessID,e.szExeFile
            if pid>4 and pid!=self.game and (h:=k.OpenProcess(0x1000,False,pid)):
                h=W.HANDLE(h);c=[C.c_uint64() for _ in range(4)];io=(C.c_uint64*6)()
                if k.GetProcessTimes(h,*[C.byref(x) for x in c]):
                    k.GetProcessIoCounters(h,io);cpu,rw=c[2].value+c[3].value,io[3]+io[4];was=self.last.get((pid,c[0].value),(0,0) if self.last else (cpu,rw));seen[pid,c[0].value]=(cpu,rw)
                    use[name]=use.get(name,0)+(cpu-was[0])/1e5/span;disk+=rw-was[1]
                k.CloseHandle(h)
            ok=k.Process32NextW(s,C.byref(e))
        k.CloseHandle(s);self.last=seen;top=sorted(((round(v),n) for n,v in use.items() if v>=20),reverse=True)[:4]
        return {'pc':round(100*(1-(idle-old[0])/max(all_-old[1],1))) if old else 0,'free_mb':m.free>>20,'others':[[n,v] for v,n in top],'others_mb_s':round(disk/span/(1<<20))}
def second(t):h,m,s=map(int,t.split(':'));return h*3600+m*60+s
def beside(rows,t,ms):   # the rows of a stall that ended at t -> one line
    end=second(t);v=[x for x in rows if end-ms/1000-1<=second(x['t'])<=end+1 and 'pc' in x]
    if not v:return ''
    mean=lambda f:sum(f(x) for x in v)/len(v);use={}
    for x in v:
        for n,c in x['others']:use[n]=use.get(n,0)+c/len(v)
    return f"PC 전체 {mean(lambda x:x['pc']):.0f}%, 게임 {mean(lambda x:x['cpu'])/100:.1f}코어, 여유 메모리 {min(x['free_mb'] for x in v)/1024:.1f} GB, 다른 프로그램의 읽기·쓰기 {mean(lambda x:x['others_mb_s']):.0f} MB/s, 많이 쓴 것: "+(', '.join(f'{n} {c/100:.1f}코어' for n,c in sorted(use.items(),key=lambda q:-q[1])[:4]) or '없음')
class Game:
    def __init__(self,pid):
        self.h=W.HANDLE(k.OpenProcess(0x410,False,pid));self.base=0;self.pid=pid;self.trees_at=0;self.scanned=-99;self.misses=0;self.scanning=None
        if not self.h.value:raise SystemExit('게임을 읽을 권한을 얻지 못했습니다.')
    def read(self,a,n):
        b=C.create_string_buffer(n);c=C.c_size_t();return b.raw if a and k.ReadProcessMemory(self.h,C.c_void_p(a),b,n,C.byref(c)) and c.value==n else None
    def q(self,a):
        b=self.read(a,8);return struct.unpack('<Q',b)[0] if b else 0
    def alive(self):
        c=W.DWORD();return bool(k.GetExitCodeProcess(self.h,C.byref(c))) and c.value==259
    def cpu(self):
        t=[C.c_uint64() for _ in range(4)];k.GetProcessTimes(self.h,*[C.byref(x) for x in t]);return (t[2].value+t[3].value)/1e7
    def memory(self):
        m=MEM();m.cb=C.sizeof(m);k.K32GetProcessMemoryInfo(self.h,C.byref(m),m.cb);return m.work>>20,m.page>>20
    def terrain(self):   # (world, one byte a cell)
        world=self.q(self.base+ROOT)
        if not world:return 0,None
        table=self.read(world+HEX_TABLE,HEX_COUNT*8)
        if not table:return world,None
        at=struct.unpack('<%dQ'%HEX_COUNT,table);good=[a for a in at if a]
        if len(good)<HEX_COUNT:return world,None
        low,high=min(good),max(good)+0x40
        if high-low<64<<20:
            block=self.read(low,high-low)
            if block:return world,bytes(block[a-low+TERRAIN] for a in at)
        out=bytearray()
        for a in at:
            b=self.read(a+TERRAIN,1)
            if not b:return world,None
            out+=b
        return world,bytes(out)
    def provinces(self,world):   # [[주 이름, 지역이점 이름, 필요한 성 수]] of the seventeen (map1224-30)
        out=[]
        for i in range(1,18):
            s=self.read(self.q(world+0xDC80+i*8),0x40);g=self.read(self.q(world+0x85990+i*8),0xA0)
            if not s or not g:return None
            word=lambda b,n:b[0x10:0x10+n*2].decode('utf-16le','replace').split('\0')[0]
            out.append([word(s,5),word(g,7),g[0x95]])
        return out
    def scenery(self,world):   # the hundred scenic places as one number each (its cell), what is found, and whether the cell says so too (map1224-85)
        table=self.read(world+0x85A90+8,800);cells=self.read(world+HEX_TABLE,HEX_COUNT*8);items=self.read(world+0x77B18,202*8)
        if not table or not cells or not items:return None
        out=[];looks=[];live=found=wrong=0
        for k,a in enumerate(struct.unpack('<100Q',table),1):
            s=self.read(a,0x64)
            if not s:return None
            looks.append('/'.join([s[o:o+38].decode('utf-16le','replace').split('\0')[0] for o in (0x10,0x36)]+[str(s[0x5E]),str(s[0x60])]))
            at=struct.unpack_from('<H',s,0x5C)[0];out.append(at);h=self.read(struct.unpack_from('<Q',cells,at*8)[0],0x20) if at<HEX_COUNT else None
            if h and struct.unpack_from('<H',h,0x12)[0]:live+=1;found+=s[0x5F]&1;wrong+=h[0x1E]!=k
        hidden=sum(1 for a in struct.unpack('<202Q',items)[1:] if (b:=self.read(a+0x50,1)) and b[0]==2)
        return {'cells':out,'live':live,'found':found,'wrong':wrong,'hidden':hidden,'looks':zlib.crc32('|'.join(looks).encode('utf-8'))}
    def officers(self,world):   # who is sworn to whom, and who wears an added face: out of the officers themselves (sworn1225, artmix1226)
        table=self.read(world+0x158+8,6000*8)
        if not table:return None
        at=struct.unpack('<6000Q',table);some=[a for a in at if a]
        if not some:return None
        low,high=min(some),max(some)+0x180;block=self.read(low,high-low) if high-low<64<<20 else None;groups={};faces=[]
        for n,a in enumerate(at,1):
            b=block[a-low:a-low+0x180] if a and block else self.read(a,0x180) if a else None
            if not b or struct.unpack_from('<H',b,0x10)[0]!=n:continue   # an empty place
            face,sworn=struct.unpack_from('<H',b,0xA6)[0],struct.unpack_from('<H',b,0xBC)[0]
            if not sworn and not 7000<=face<=7999:continue
            name=''.join(b[o:o+14].decode('utf-16le','replace').split('\0')[0] for o in (0x12,0x20))
            if sworn:groups.setdefault(sworn,[]).append([n,name,b[0xE6]])
            if 7000<=face<=7999:faces.append([n,name,face])
        return {'sworn':sorted(groups.values()),'faces':faces}
    def ships(self,world,terrain):   # {troop: [leader, ship, supply]} and {ship: [troops, on water, on 격류]} (ships1226)
        table=self.read(world+0x7E838+8,500*8);out={};afloat={}
        for n,a in enumerate(struct.unpack('<500Q',table) if table else (),1):
            b=self.read(a,0x30) if a else None
            if not b:continue
            leader,men,cell=(struct.unpack_from('<H',b,o)[0] for o in (0x12,0x16,0x2A))
            if b[0x10] not in (1,2) or not 0<leader<=6000 or not men or cell>=HEX_COUNT:continue
            out[n]=[leader,b[0x1C],b[0x10]==2];c=afloat.setdefault(b[0x1C],[0,0,0]);c[0]+=1;c[1]+=terrain[cell] in (14,24);c[2]+=terrain[cell]==24
        return out,afloat
    def troops(self,world):   # {troop: [leader, the formation it stands in, 1 on water, cell, steps to the middle of the city it goes to]} (facing1228)
        table=self.read(world+0x7E838+8,500*8);out={}
        for n,a in enumerate(struct.unpack('<500Q',table) if table else (),1):
            b=self.read(a,0x40) if a else None
            if not b or b[0x10]!=1:continue
            leader,men,cell,goal=(struct.unpack_from('<H',b,o)[0] for o in (0x12,0x16,0x2A,0x3A))
            if not 0<leader<=6000 or not men or cell>=HEX_COUNT:continue
            far=None
            if b[0x38]==5 and 0<goal<52 and (c:=self.read(self.q(world+0xDD38+goal*8)+0x4E,2)):
                m=self.read(self.q(world+0x6DA98+struct.unpack('<H',c)[0]*8)+0x10,2)
                if m:far=game_check.steps(cell,struct.unpack('<H',m)[0])
            h=self.read(self.q(world+HEX_TABLE+cell*8)+0x10,1);wet=bool(h and (d:=self.read(self.q(world+0x73860+h[0]*8)+0x2C,1)) and d[0]&2)   # as 22CB80
            out[n]=[leader,b[0x1C if wet else 0x1B],int(wet),cell,far]
        return out
    def tree_map(self):
        r=self.q(self.trees_at+0x70D0) if self.trees_at and self.q(self.trees_at)==self.base+TREES_VT else 0
        if not r or self.q(r)!=self.base+RES_VT:
            if self.scanning:   # beside the once-a-second rows: the heap is several GB
                if self.scanning.is_alive():return None
                self.scanning=None;self.misses=0 if self.trees_at else self.misses+1;self.scanned=time.monotonic();return None
            self.trees_at=0
            if self.misses>=3 or time.monotonic()-self.scanned<20:return None   # a scan reads the whole heap: never again and again
            self.scanning=threading.Thread(target=self.scan,daemon=True);self.scanning.start();return None
        return self.read(self.q(r+0x58),TREE_MAP) if r else None
    def scan(self):   # the object has no known static pointer: look for its vtable in the heap, once
        want=struct.pack('<Q',self.base+TREES_VT);a=0;m=MBI()
        while k.VirtualQueryEx(self.h,a,C.byref(m),C.sizeof(m)):
            if m.state==0x1000 and m.type==0x20000 and m.prot==4:
                for off in range(0,m.size,32<<20):
                    b=self.read(m.base+off,min(32<<20,m.size-off));i=b.find(want) if b else -1
                    while i>=0:
                        s=m.base+off+i
                        if self.q(self.q(s+0x70D0))==self.base+RES_VT:self.trees_at=s;return
                        i=b.find(want,i+1)
            a=m.base+m.size
U=C.WinDLL('user32');U.IsHungAppWindow.argtypes=[W.HWND];U.GetWindowThreadProcessId.argtypes=[W.HWND,C.c_void_p]
SEE=C.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM);U.EnumWindows.argtypes=[SEE,W.LPARAM];U.IsWindowVisible.argtypes=[W.HWND]
def window_of(pid):   # only asked whether Windows calls it not responding; nothing is sent to it
    found=[]
    def see(h,_):
        p=W.DWORD();U.GetWindowThreadProcessId(h,C.byref(p))
        if p.value==pid and U.IsWindowVisible(h):found.append(h)
        return True
    U.EnumWindows(SEE(see),0);return found[0] if found else 0
ORIGINAL_PROVINCES='유주 병주 기주 청주 서주 회남 연주 예주 사례 경조 량주 양주 교주 형주북부 형주남부 익주 남중'.split()
def province_files():   # {scenario: its rows}, of the scenarios that name all seventeen
    out={}
    for p in (Path(san14_paths.game_root())/'AI_TacticsMod/시나리오').glob('*.s14scn'):
        name={11:{},12:{}};need={}
        for l in p.read_text('utf-8',errors='replace').splitlines():
            a=l.split(' ',3)
            if a[0]=='text' and len(a)==4 and a[2] in ('11','12'):name[int(a[2])][int(a[1])]=a[3]
            elif a[0]=='geo' and a[2]=='0':need[int(a[1])]=int(a[3])
        if len(name[11])==len(name[12])==len(need)==17:out[p.stem]=[[name[11][i],name[12][i],need[i]] for i in range(1,18)]
    return out
def judge_provinces(rows,worlds,bad,good,seen):   # the last sight of each world: names, 지역이점 and the cities asked for
    files=province_files()
    for i,(at,what) in enumerate(worlds):
        end=worlds[i+1][0] if i+1<len(worlds) else '99';mine=[x['provinces'] for x in rows if at<=x['t']<end and x.get('provinces') and any(r[0] for r in x['provinces'])]   # all blank = the world is being taken down
        if len(mine)<4 or what=='편집 중':continue
        now=mine[-1];same=[n for n,v in files.items() if v==now];plain=[x[0] for x in now]==ORIGINAL_PROVINCES
        if what=='원작':(good if plain else bad).append(f"{at} 원작 게임의 주 이름 17곳이 {'원래대로' if plain else '원작과 다름: '+' '.join(x[0] for x in now)}")
        elif same:good.append(f'{at} {what}: 주 이름·지역이점·필요한 성 수 17곳이 「{same[0]}」 파일과 같음')
        elif plain:seen.append(f'{at} {what}: 주 이름이 원작 그대로(이름을 고치지 않은 시나리오면 정상)')
        else:bad.append(f"{at} {what}: 주와 지역이점이 어느 시나리오 파일과도 다름: "+' '.join(f'{a}/{b}/{c}' for a,b,c in now))
def judge_scenery(rows,worlds,bad,good,seen):   # map1224-85: the places stand where the file (or the shipped game) puts them; how many were found since
    want={}
    for p in (Path(san14_paths.game_root())/'AI_TacticsMod/시나리오').glob('*.s14scn'):
        own={int(a[1]):int(a[3]) for a in (l.split() for l in p.read_text('utf-8',errors='replace').splitlines() if l.startswith('scenic ')) if a[2]=='0'}
        if own:want[p.stem]=own
    for i,(at,what) in enumerate(worlds):
        end=worlds[i+1][0] if i+1<len(worlds) else '99';mine=[x['scenery'] for x in rows if at<=x['t']<end and x.get('scenery') and x['scenery']['live']]
        if not mine or what=='편집 중':continue
        now=mine[-1];same=[n for n,o in want.items() if all(now['cells'][k-1]==c for k,c in o.items())];plain=zlib.crc32(struct.pack('<100H',*now['cells']))==ORIGINAL_SCENERY
        said=f"{at} {what}: 명승지 {now['live']}곳(찾은 곳 {mine[0]['found']}→{now['found']}), 숨은 보물 {mine[0]['hidden']}→{now['hidden']}"
        if now['wrong']:bad.append(f"{said}, 칸 표식이 틀린 곳 {now['wrong']}")
        elif what=='원작' and not plain:bad.append(said+', 자리가 원작과 다름')
        elif what=='원작' and now.get('looks')!=ORIGINAL_SCENIC_LOOKS:seen.append(said+', 자리는 원작 그대로인데 이름·모형·그림이 원작 자료와 다름')
        elif same or plain:good.append(said+f", 자리는 {'「'+same[0]+'」 파일' if same else '원작'} 그대로")
        else:seen.append(said+', 자리가 원작이나 시나리오 파일과 다름(이 게임을 시작한 뒤 파일을 고쳤으면 정상)')
AUDIT_RULES=[x for x in re.findall(r'"([^"]*)"',(P/'src/scenario_editor_audit.h').read_text('utf-8',errors='replace').partition('n[Rules]={')[2].partition('};')[0])]
def brothers(group):return '·'.join(name+('(사망)' if status==9 else '') for _,name,status in group)
def judge_officers(rows,worlds,bad,good,seen,check):   # the first and the last sight of each world: which bands are new, and that no more than three living are in one
    for i,(at,what) in enumerate(worlds):
        end=worlds[i+1][0] if i+1<len(worlds) else '99';mine=[x['officers'] for x in rows if at<=x['t']<end and x.get('officers')]
        if not mine or what=='편집 중':continue
        first={tuple(o[0] for o in g if o[2]!=9) for g in mine[0]['sworn']};last=mine[-1]
        for g in last['sworn']:
            living=[o for o in g if o[2]!=9]
            if tuple(o[0] for o in living) in first or len(living)<2:continue
            was=[brothers(x) for x in mine[0]['sworn'] if {o[0] for o in x}&{o[0] for o in g}]
            say=f"{at} {what}: 의형제 {brothers(g)}, 살아 있는 {len(living)}명 (처음: {', '.join(was) or '없음'})"
            (bad if len(living)>3 else good).append(say)
            gone={o[0] for x in mine[0]['sworn']+last['sworn'] for o in x if o[2]==9}   # one who died keeps his old number: he may stand alone by now
            if len(living)<=3 and any({o[0] for o in x}&{o[0] for o in living} and {o[0] for o in x}&gone for x in mine[0]['sworn']):check['의형제'].append(brothers(living))
        old={(n,f) for n,_,f in mine[0]['faces']};new=[f'{name} {f}번' for n,name,f in last['faces'] if (n,f) not in old]
        if last['faces']:good.append(f"{at} {what}: 추가 그림을 얼굴로 쓰는 무장 {len(last['faces'])}명"+(f", 그동안 바뀐 무장 {', '.join(new[:8])}" if new else ''))
def judge_turns(rows,worlds,good,seen):   # the clock between the first sights of two 순 that follow each other; in a demo that is the length of a turn
    sec=lambda t:sum(int(x)*k for x,k in zip(t.split(':'),(3600,60,1)))
    for i,(at,what) in enumerate(worlds):
        end=worlds[i+1][0] if i+1<len(worlds) else '99';turns=[];was=None
        for x in rows:
            if not at<=x['t']<end or not x.get('day'):continue
            d=x['day']//10
            if was and d==was[0]:continue
            if was and d==was[0]+1:turns.append(((sec(x['t'])-sec(was[1]))%86400,x['t'],x['day']))
            was=(d,x['t'])
        if len(turns)<3:continue
        s=sorted(turns);most=', '.join(f'{a}초({t}, {d//360}년 {d%360//30+1}월)' for a,t,d in s[:-4:-1])
        (seen if s[len(s)//2][0]>=20 else good).append(f'{at} {what}: {len(turns)}순, 한 순에 걸린 시간 중앙값 {s[len(s)//2][0]}초, 가장 긴 순 {most} (데모플레이가 아니면 사람이 쓴 시간이 들어 있음)')
SHIPS={11:'주가',12:'몽충',13:'누선',15:'판옥선',16:'거북선',17:'안택선',18:'세키부네',20:'수송선'}
FORMS=dict(zip((1,2,3,4,5,6,7,8,9,10,14),('어린','봉시','안행','방원','학익','장사','추행','정란','충차','투석','사이')))
SHAPES=['개마무사','백제 중기병','노당','코끼리병','검차','몽골 궁기병','화차','대완구','팽배수','승병','의병','조총병','기마무사','절강병','호표기','백마의종','대극사','함진영','강족 낙타병','원융노병','백이병','무당비군','해번병','등갑병','맹수 부대','황건 역사','벽력거','목우유마','호랑이병','조선 장군','조선 기마 궁수','홍의장군']   # the order of src/scenario_troop_rules.h
def model_word(k):return ship_word(15+k) if k<4 else SHAPES[k-4] if k-4<len(SHAPES) else f'모형 {k}번'   # k: 0..3 a ship, then the shapes of the troops (troops1227)
def ship_word(n):return SHIPS.get(n) or FORMS.get(n) or (f'새 진형 {n-20}' if 21<=n<=120 else f'{n}번 배')
def judge_ships(rows,worlds,bad,good,seen):   # ships1226-24: a fighting troop always holds the original's number of its stage (what stands there is the editor's own table); the supply ships are 17, 18 and 20
    before={}
    for i,(at,what) in enumerate(worlds):
        end=worlds[i+1][0] if i+1<len(worlds) else '99';mine=[x for x in rows if at<=x['t']<end and x.get('ships')];most={}
        if not mine or what=='편집 중':continue
        was={};changed=set();odd=set()
        for x in mine:
            for n,s in x['ships'].items():
                if n in was and was[n][0]==s[0] and was[n][2]==s[2] and was[n][1]!=s[1]:changed.add(f"{x['t']} 부대 {n}(무장 {s[0]}) {ship_word(was[n][1])} → {ship_word(s[1])}")
                if s[1] not in ((17,18,20) if s[2] else (11,12,13)):odd.add((bool(s[2]),s[1],n))
            was=x['ships']
            for k,c in x.get('afloat',{}).items():most[k]=[max(a,b) for a,b in zip(most.get(k,[0,0,0]),c)]
        if odd:bad.append(f"{at} {what}: 원작에 없는 배 번호를 가진 부대 {len(odd)}개: "+', '.join(f"{'수송 ' if s else ''}부대 {n} = {k}" for s,k,n in sorted(odd)[:6]))
        if changed:seen.append(f"{at} {what}: 나가 있는 부대의 배가 바뀜(같은 무장이 다시 나온 것이면 정상): {', '.join(sorted(changed)[:6])}")
        if '세이브' in what and before:
            both=[n for n,s in mine[0]['ships'].items() if n in before and before[n][0]==s[0]];off=[n for n in both if before[n][1]!=mine[0]['ships'][n][1]]
            if both:(bad if len(off)*2>len(both) else seen if off else good).append(f'{at} 불러온 뒤 같은 부대 {len(both)}개 가운데 배가 달라진 부대 {len(off)}개')
        if any(c[1] for c in most.values()):good.append(f"{at} {what}: 가장 많을 때 배마다 부대/물 위/격류 "+', '.join(f"{ship_word(int(k))} {'/'.join(map(str,c))}" for k,c in sorted(most.items(),key=lambda x:int(x[0]))))
        before=was
def differ(a,b):return [i for i in range(len(a)) if a[i]!=b[i]] if a!=b else []
def load(path):raw=zlib.decompress(Path(path).read_bytes());return raw[:HEX_COUNT],raw[HEX_COUNT:]
LINE=re.compile(r'^(\S+) .*? thread=\d+ (\w+)(?: army=(-?\d+) value=(-?\d+) hex=(-?\d+))?');DAY=re.compile(r' day=(\d+) ');THREAD=re.compile(r' thread=(\d+) ')
class Three(list):day=thread=0   # army, value, hex; the day of the game the line was written on, and the thread
def parse(x):   # one kept line -> (time of the watch, name, Three)
    m=LINE.match(x)
    if m:v=Three(int(n or 0)&0xFFFFFFFF for n in m.groups()[2:]);d=DAY.search(x);v.day=int(d[1]) if d else 0;v.thread=int(THREAD.search(x)[1]);return m[1],m[2],v
def events(folder):
    for x in (folder/'log.txt').read_text('utf-8',errors='replace').splitlines():
        if e:=parse(x):yield e
class Judge:
    """The mod's own diagnostic lines, one after another -> problems. Numbers: local712 (a bad run) had 23,311 trees off the ground in a new
    game and 1 after a load, 1,416 tiles with trees where the map has none and 12 after a load."""
    def __init__(self):self.bad=[];self.seen=[];self.stalls=[];self.backdrop=[];self.steps=[];self.parts={};self.trees=[];self.closed=False;self.edited=0;self.worlds=[];self.captured=False;self.tribes={};self.rules=[];self.force={};self.roads={};self.audit={};self.ships={};self.months=[];self.shown={'컷인':[0,0],'글씨':[0,0]};self.taken=self.written=self.oaths=0
    def line(self,t,name,v):
        n=len(self.bad);a,b,c=v
        if name=='terrain_trees_height':
            self.trees.append((t,a,b/100))
            if a>20:self.bad.append(f'{t} 나무가 땅에서 뜸(또는 묻힘): {a}그루, 가장 큰 차이 {b/100:.1f} m')
        elif name=='terrain_trees_planted' and b>100:self.bad.append(f'{t} 지도에 없는 자리에 남은 나무: {b}묶음')
        elif name=='terrain_trees_look_failed':self.bad.append(f'{t} 나무 점검이 실패함')
        elif name=='terrain_rocks_left' and a:self.bad.append(f'{t} 바뀐 땅에 남은 원작 바위·집: {a}개')
        elif name=='terrain_quick_map' and (a in (2,3,7) or a in (5,6) and not b):self.bad.append(f'{t} 빠른 지도 파일 이상: 종류 {a}')
        elif name=='start_backdrop':
            self.backdrop.append((t,a,b))
            if c:self.bad.append(f'{t} 시나리오에 담긴 둘레 그림을 읽지 못함: 땅 자료로 대신 그림')
        elif name in ('scenario_editor_flush_time','terrain_quick_wait') and b>=20000:self.seen.append(f"{t} {'지도 표시를 넘긴' if name[0]=='s' else '빠른 지도 파일을 기다린'} 시간 {b/1000:.0f} ms")
        elif name in ('scenario_editor_flush_part','terrain_marks_part','terrain_bulk_part') and b>=20000:self.parts.setdefault(f"{ {'s':'넘기기','m':'표시','b':'그리기'}[name.split('_')[-2][0] if name[0]=='t' else 's']} {a}",[]).append(b/1000)
        elif name=='scenario_editor_start_step':
            if a==0 or not self.steps:self.steps.append((t,[]))
            self.steps[-1][1].append(b/1000)
        elif name=='start_backdrop_capture':
            self.captured=True
            if not b:self.bad.append(f'{t} 시작 전 화면 둘레 그림을 바꿀 수 있게 만들지 못함')
        elif name=='start_backdrop_other':self.captured=True;self.seen.append(f'{t} 둘레 그림이 원작 것이 아님(다른 모드): 손대지 않음')
        elif name=='encircle_button':   # encirclebtn1224: (nodes of the row, made, icon)
            if b:self.seen.append(f'{t} 포위점령 버튼을 만듦')
            else:self.bad.append(f'{t} 포위점령 버튼을 만들지 못함(버튼 줄 노드 {a}, 기대 147)')
        elif name=='encircle_button_click':self.seen.append(f"{t} 포위점령 버튼 누름: 창 {'열림' if a else '닫힘'}")
        elif name=='encircle_installed' and not c:self.bad.append(f'{t} 포위점령 땅 칠하기 훅이 걸리지 않음(18D6E9)')
        elif name=='encircle_ground':   # uiview1226-13: (lists on | plan << 8, cells of the land | to take << 16, nodes in use)
            self.seen.append(f"{t} 포위점령 땅 칠하기: {'켜짐' if a&3 else '걷음'}, 포위될 땅 {b&65535}칸, 점령할 지역 {b>>16}칸, 목록 저장소 {c}/32768")
        elif name=='encircle_ground_room':self.bad.append(f'{t} 포위점령 땅을 칠할 자리가 모자람: {a}칸, 저장소 {b}/{c}')
        elif name=='encircle_broken':self.bad.append(f'{t} 포위점령 도우미가 멈춤: 자리 {a}')
        elif name=='host_service_full':self.bad.append(f'{t} Host 서비스 표가 꽉 차서 기능 연결 하나가 거절됨')   # 64 until local769
        elif name=='perf_spike' and a>=1000:self.stalls.append((a,t))
        elif name=='load_host_phase' and a==1:self.worlds.append((t,'원작'))   # until one of the next three says otherwise
        elif name=='scenario_editor_new_game_applied':self.edited+=1;self.worlds.append((t,'편집 시나리오'))
        elif name=='scenario_editor_save_applied':self.worlds.append((t,'편집 세이브'))
        elif name=='scenario_editor_session':self.worlds.append((t,'편집 중'))
        elif name in ('scenario_editor_tribes_installed','scenario_editor_years_installed'):   # map1224-16
            if a!=7 or b:self.bad.append(f"{t} {'이민족 규칙' if 'tribes' in name else '표시 연도'} 훅이 다 걸리지 않음: {a:03b}, 못 건 자리 {b}")
        elif name=='scenario_editor_officer_room':   # map1224-35..61 (local730)
            (self.rules if a else self.bad).append(f"{t} 신무장 1000칸 {'켜짐' if a else f'켜지지 않음(훅 {b}번에서 멈춤)'}")
        elif name=='scenario_editor_officer_room_rejected':self.bad.append(f'{t} 신무장 1000칸: 원작 바이트가 {a}번 자리에서 달라 쉼')
        elif name=='scenario_editor_officer_room_kept' and not b:self.bad.append(f'{t} 신무장 등록 파일을 쓰지 못함(151번째 뒤 {a}명)')
        elif name=='scenario_editor_officer_room_save':self.rules.append(f"{t} 세이브의 무장 칸 {b}개({'151번째 뒤 신무장 있음' if a else '원작에서도 열림'})")
        elif name=='scenario_editor_share_init' and a!=b:self.bad.append(f'{t} 공유 얼굴 훅 {a}/{b}개만 걸림')
        elif name in ('extra_traits_installed','extra_tactics_installed'):self.rules.append(f"{t} 새 {'개성' if 'traits' in name else '전법'} 1000개: 원작 자리 {a}곳에 걸림")   # traits1227
        elif name in ('extra_traits_rejected','extra_tactics_rejected'):self.bad.append(f"{t} 새 {'개성' if 'traits' in name else '전법'} 1000개: 걸지 못함(단계 {a}, {b})")
        elif name in ('scenario_editor_extra_traits','scenario_editor_extra_tactics'):self.rules.append(f"{t} 새 {'개성' if name.endswith('traits') else '전법'} {a}개를 넣거나 비움")
        elif name in ('scenario_editor_extra_traits_back','scenario_editor_extra_tactics_back'):(self.bad if b else self.rules).append(f"{t} 불러온 판의 새 {'개성' if 'traits' in name else '전법'}: 무장과 부대의 칸 {a}개를 되돌림{f', 되돌리지 못한 칸 {b}개' if b else ''}")
        elif name=='scenario_editor_tactic_refused':self.bad.append(f'{t} 전법 {a&65535}번의 {a>>16}번 값을 게임이 받지 않음')
        elif name=='scenario_editor_share_unresolved':self.bad.append(f'{t} 공유 얼굴 훅 자리를 찾지 못함')
        elif name=='scenario_editor_tactic_face_init' and a!=b:self.bad.append(f'{t} 새 전법의 대장 얼굴 컷인 훅 {a}/{b}개만 걸림')   # audit1226-13
        elif name=='scenario_editor_cut_face':self.rules.append(f'{t} 새 전법 {a}번이 큰 연출로 나옴(무장 {b}번의 얼굴)')
        elif name=='scenario_editor_tactic_art_init':(self.bad if a!=b else self.rules).append(f"{t} 전법 그림 훅 {a}/{b}개{'만' if a!=b else '가 모두'} 걸림")
        elif name.startswith('scenario_editor_') and name.endswith('_unresolved'):self.bad.append(f'{t} 편집기 훅 자리를 찾지 못함: {name} {a:x}')
        elif name=='scenario_editor_audit_hit':   # rule|phase<<6|id<<8, detail; phase 0 at the start, 1 new, 2 still there after 30 days
            what=f"{AUDIT_RULES[a&63] if a&63<len(AUDIT_RULES) else a&63} {a>>8}({b})"
            tribe=(a&63)<16 and 4001<=(a>>8)<=4200   # an officer of the tribes comes to serve and goes home again; a post stays written on him (강투장, 2026-12-24)
            if a>>6&3==2:(self.seen if tribe else self.bad).append(f"{t} 30일 넘게 어긋난 채 남음{'(이민족 무장)' if tribe else ''}: {what}")
            else:self.audit.setdefault(('시작부터 어긋남','도중에 잠깐 어긋남')[a>>6&1],[]).append(what)
        elif name=='scenario_editor_audit_idle':   # 46..50 are the tribes: they have no turn of that kind
            if (a&255)<46:self.bad.append(f'{t} 두 달 동안 부대도 자원 변화도 없는 세력 {a&255}(현역 {b}명): 그 세력의 차례가 돌지 않는 듯')
        elif name=='scenario_editor_audit_month':self.months.append((t,a&255,a>>8&255,a>>16,b&65535))
        elif name=='scenario_editor_faces_seated':(self.bad if b else self.rules).append(f'{t} 시나리오 얼굴 {a&65535}장, 번호를 옮긴 얼굴 {a>>16}장, 그림이 없는 얼굴 {b}장')
        elif name in ('scenario_editor_letter_shown','scenario_editor_cut_made'):   # s14scn1225-10: 0 = the game made no texture of it
            self.shown['글씨' if name.endswith('letter_shown') else '컷인'][0 if b else 1]+=1
            what='전법 글씨' if name.endswith('letter_shown') else '전법 컷인';(self.rules if b else self.bad).append(f"{t} {what} {a&65535}번 그림 {'나옴' if b else '안 나옴(회색 칸)'}")
        elif name=='scenario_editor_letter_places':   # artmix1226-6: the battle has a place for each letter of the picture, whatever the name is
            if (a>>16)==0xB and not b>>8:self.bad.append(f"{t} 전법 글씨 {a&65535}번 그림의 글자 수를 읽지 못함(이름의 글자 수 {b&255}로 놓음)")
            elif (a>>16)==0xB and b>>8!=b&255:self.rules.append(f"{t} 전법 글씨 {a&65535}번 그림: 이름은 {b&255}글자, 그림은 {b>>8}글자 → {b>>8}글자 자리에 놓음")
        elif name=='scenario_editor_shelf':self.seen.append(f"{t} 시나리오 그림 목록: 시나리오 {a}개, 그림 {b}장")   # artmix1226
        elif name=='scenario_editor_art_written':
            self.written+=bool(b);(self.rules if b else self.bad).append(f"{t} 저장: 그림 {a}장을 .s14art에 {'담음' if b else '담지 못함'}")
        elif name=='scenario_editor_art_taken':
            self.taken+=bool(b);(self.rules if b else self.bad).append(f"{t} 시나리오 그림을 고름: {f'{b}번으로 넣음' if b else '번호를 주지 못함'}")
        elif name=='mediation_sworn':
            self.oaths+=b in (2,3);(self.rules if b in (2,3) else self.bad).append(f"{t} 의형제를 맺음: 대표 {a}번, 살아 있는 의형제 {b}명")   # sworn1225
        elif name=='scenario_editor_stand_in':self.bad.append(f'{t} 그림 {a}번의 파일이 없어 2000번 얼굴이 대신 나옴')
        elif name=='scenario_editor_art_refused':self.bad.append(f'{t} 공유 그림 {a:08x}의 {b&255}번 크기가 맞지 않아 쓰지 않음')
        elif name=='scenario_editor_packs':self.rules.append(f'{t} 함께 온 시나리오 {a}개를 넣음, 플레이어 것이라 그대로 둔 것 {b}개')
        elif name=='scenario_editor_import':self.rules.append(f'{t} 옛 공유본 가져오기: 시나리오 {a>>16}개 가운데 {a&65535}개, 얼굴 {b}장')
        elif name=='scenario_editor_seat':self.rules.append(f'{t} 세력 데려오기: 세력 {a&255}, 온 무장 {b&65535}명, 뺀 것 {b>>16}건')
        elif name=='scenario_editor_tribe_rule':k=(a>>8,a&255);self.tribes.setdefault(k,[]).append(b)
        elif name=='scenario_editor_tribe_settle':self.rules.append(f'{t} 이민족 {a&255}을 영역 {a>>16}, 칸 {b&65535}에 세움({b>>16}칸)')
        elif name=='scenario_editor_tribe_settle_refused':self.seen.append(f'{t} 이민족 {a&65535} 세우기를 거절함: 까닭 {a>>16}, 칸 {b}')
        elif name=='scenario_editor_year_shown':self.years=(a&65535,a>>16)
        elif name=='scenario_editor_year_answer':self.rules.append(f"{t} 연도 물음의 답: {'함께 옮김' if a else '시작 연도만'} {b>>16} → {b&65535}")
        elif name in ('scenario_editor_policies_install','scenario_editor_flags_install'):   # map1224-20..23
            if not a:self.bad.append(f"{t} {'정책 개성' if 'polic' in name else '깃발 글자'} 훅이 걸리지 않음")
        elif name=='scenario_editor_policy_refused':self.bad.append(f'{t} 정책 효과 {a&65535}의 Lv{(a>>16)+1} 값 {b}을 쓰지 못함')
        elif name=='scenario_editor_policy_value':self.force.setdefault('정책 효과 값',set()).add(f'{a&65535} Lv{(a>>16)+1}={b&0xFFFFF}')
        elif name=='scenario_editor_policy_trait':self.force.setdefault('개성을 주는 정책',set()).add(f'{a}: 개성 {b&65535}, Lv{b>>16}부터')
        elif name=='scenario_editor_policy_traits':self.rules.append(f'{t} 정책 개성: 세력 {a}곳이 개성 {b}개를 받음')
        elif name=='scenario_editor_flag_letter' and b:self.force.setdefault('깃발 글자',set()).add(f'세력 {a} 「{chr(b&65535)}」')
        elif name=='scenario_editor_flag_shown':self.force.setdefault('원작 화면이 받은 깃발 글자',set()).add(chr(a&65535))
        elif name=='scenario_editor_council':self.seen.append(f'{t} 시정 자리에 맞지 않는 무장을 {a}번 정리함')
        elif name=='scenario_editor_seats':
            self.rules.append(f'{t} 시정 줄 {a&65535}개의 자리 수를 원작 함수와 견줌, 고친 주의 값 {b&65535}개')
            if a>>16:self.bad.append(f'{t} 시정 자리 수가 원작 함수와 다르거나 7칸을 넘은 줄 {a>>16}개')
            if b>>16:self.bad.append(f'{t} 고친 주의 값 {b>>16}개가 게임에 없음')
        elif name=='scenario_editor_plans':
            self.rules.append(f'{t} 방책 {a&65535}개를 새 게임에 씀')
            if a>>16:self.bad.append(f'{t} 방책 {a>>16}개를 쓰지 못함')
        elif name=='group_board_installed':self.rules.append(f'{t} 여러 부대 이동 훅이 모두 걸림')   # groupmove1224
        elif name.startswith('group_board_') and name.endswith('_rejected') or name=='group_board_broken':self.bad.append(f'{t} 여러 부대 이동이 멈춤: {name} {a}')
        elif name=='group_board_lost':self.bad.append(f'{t} 배치판이 보내지 못하고 닫힘: 명령 {a}개를 잃음')
        elif name=='group_board_assets':
            if a==31:self.rules.append(f'{t} 배치판의 원작 글씨·진형 마커·버튼·스크롤을 읽음')
            else:self.bad.append(f'{t} 배치판이 원작 글씨나 진형 마커를 읽지 못함 (읽은 것 {a}, 모두면 31)')
        elif name=='group_board_open':self.rules.append(f'{t} 부대 {a}개를 골라 배치를 시작함')
        elif name=='group_board_drop':   # c: 0 nothing, 1 the original's menu, 2 진군 at once
            last=getattr(self,'drops',[]);self.drops=(last+[(a,b)])[-3:]
            if len({x[1] for x in self.drops})==1 and len({x[0] for x in self.drops})==3:self.bad.append(f'{t} 서로 다른 무장 셋을 끌어 놓았는데 모두 같은 칸 {b}: 게임의 마우스 칸이 멈춘 듯')
            self.rules.append(f"{t} 무장 {a}을 칸 {b}에 끌어 놓음: {('아무 일 없음','명령 메뉴','바로 진군','?')[c&3]}")
        elif name=='group_board_drop_lost':self.seen.append(f'{t} 무장 {a}을 놓았지만 받지 못함: 칸 {b}, 까닭 {c:04b}(1 칸 없음·단추 위, 2 선택이 하나가 아님, 4 선 없음, 8 원작 창)')
        elif name=='group_board_drop_all':self.rules.append(f'{t} 지금 대열 그대로 진군: {a}부대, 기준 칸 {b} → {c}')
        elif name=='group_board_ranks':(self.rules if b else self.bad).append(f'{t} 대열 중계: {a}부대 가운데 {b}부대에 중계점 {c}개')   # march1227-2
        elif name=='group_board_undo':(self.bad if b else self.rules).append(f'{t} 모두 명령 취소: {a}부대, 못 바꾼 부대 {b}')
        elif name=='group_board_stops':self.rules.append(f'{t} 전에 내린 명령을 거두어 제자리에 둔 부대 {a}개')
        elif name=='group_board_command':self.force.setdefault('배치판에서 받은 명령(무장 → 행동, 중계 수)',set()).add(f'{a} → {b&255}, {b>>8&255}')
        elif name=='group_board_lines':
            if b>300 and a*4>b:self.bad.append(f'{t} 배치판이 선을 너무 자주 다시 만듦: 지도 갱신 {b}번에 {a}번')
            else:self.rules.append(f'{t} 배치판이 선을 다시 만든 횟수 {a} (지도 갱신 {b}번)')
        elif name=='group_board_paint':
            if b<=6 and c>=100000:self.bad.append(f'{t} 배치판 그림 {a}장을 그리는 데 {c//1000} ms 걸림 (부대 하나를 더하거나 고를 때)')
            elif b>6:self.seen.append(f'{t} 배치판 그림 {b}장 가운데 {a}장을 {c//1000} ms에 그림')
        elif name=='group_board_decide':self.rules.append(f'{t} 배치판 결정: {b}부대 가운데 {a}부대에 명령')
        elif name=='group_board_routes':self.rules.append(f'{t} 길 나누기 {a&65535}번, 자리 바꾸기 {a>>16}번, 도착 합 {b} → {c}')
        elif name=='group_board_routes_last' and c>=100:self.seen.append(f'{t} 배치판 길 계산에 {c} ms 걸림')
        elif name=='mission_route_share':   # siegepath1224-7: group|goal<<16, road|roads<<8|common<<16|changed<<31, from|to<<16 (areas)
            self.roads.setdefault((c&65535,c>>16),[]).append((b&255,b>>8&255,b>>31))
        elif name=='scenario_editor_ships_install':   # ships1226-24
            e,c,l=game_check.hook_totals();whole=(a&255,a>>8&255,a>>16&255)==(e,c,l);(self.bad if not b else self.rules if whole else self.seen).append(f"{t} 진형 바꿔 읽기 훅{'이 걸리지 않음' if not b else '이 모두 걸림' if whole else ' 가운데 화면 쪽 일부가 걸리지 않음'} (입구 {a&255}/{e}, 부르는 자리 {a>>8&255}/{c}, 목록 열 {a>>16&255}/{l})")
        elif name=='scenario_editor_ships_refused':self.bad.append(f'{t} 진형 바꿔 읽기를 시작하지 못함: 시나리오의 진형 편집이 듣지 않음')
        elif name=='scenario_editor_ships_settled':self.rules.append(f'{t} 옛 세이브의 부대 {a}개의 배 번호를 원작 번호로 맞춤')
        elif name=='scenario_editor_form_value':self.force.setdefault('부대 계산이 바꿔 읽은 진형 값',set()).add(f"{ship_word(a>>8&255)} 자리의 {ship_word(a&255)} {('기동','공군','공성','파성','방어')[min(a>>16&255,4)]} {b}")
        elif name=='scenario_editor_form_reach':self.force.setdefault('바꿔 읽은 사거리',set()).add(f'{ship_word(a>>8&255)} 자리의 {ship_word(a&255)} {b}칸')
        elif name=='scenario_editor_ship_reach':(self.rules if a==2 or b!=3 else self.bad).append(f"{t} 배 사거리: 판옥선 {b}칸, "+('3칸이 그대로 동작함' if a==2 else '편의 DLL이 사거리 자리를 잡지 않아 3칸은 2칸으로 동작함' if a else '편의 DLL이 없어 3칸은 2칸으로 동작함'))   # ships1226-16
        elif name=='ship_reach_three':self.force.setdefault('싸움에서 사거리 3칸으로 물어진 배',set()).add(ship_word(a))
        elif name=='scenario_editor_ship_archives':
            if not b:self.bad.append(f"{t} 새 배 모형이 게임 자료 색인에 없음(동작 묶음 {a&1}, 배 {a>>8&255}/4): 새 배가 누선으로 보임")
            elif b!=3:self.bad.append(f"{t} 부대 모형이 게임 자료 색인에 없음({a>>16&255}/{len(SHAPES)}): 고른 모양이 원작 병사로 보임")
        elif name=='scenario_editor_ship_models' and not a:self.bad.append(f'{t} 새 배 모형을 읽는 훅이 걸리지 않음')
        elif name=='scenario_editor_ship_places':self.ships['칸']=(t,a)
        elif name=='scenario_editor_models_filled':(self.rules if (a>>12)<20000 else self.bad).append(f'{t} 배와 부대의 모형 {a&4095}개를 {(a>>12)/1000:.1f}초에 준비, 그때 게임 메모리 {b} MB')
        elif name=='scenario_editor_troop_shown':self.force.setdefault('땅에서 우리 모형으로 보인 부대',set()).add(SHAPES[a-1] if 1<=a<=len(SHAPES) else str(a))
        elif name in ('scenario_editor_ship_loaded','scenario_editor_ship_filled'):self.ships.setdefault(name[-6:],{})[a]=t
        elif name=='scenario_editor_ship_missing':self.bad.append(f'{t} {model_word(a)}의 모형을 읽지 못함: {'누선으로' if a<4 else '원작 병사로'} 보임')
        elif name=='scenario_editor_ship_shown':
            if a&255 in (15,16,17,18) and a>>8!=0x61+(a&255)-15:self.bad.append(f'{t} 물 위의 {ship_word(a&255)}: 다른 모형({a>>8})으로 보임')
            else:self.force.setdefault('물 위에서 모형을 고른 배',set()).add(ship_word(a&255))
        elif name=='scenario_editor_ship_taken':self.force.setdefault('묶음에서 꺼낸 새 모형',set()).add(model_word(a))
        elif name=='scenario_editor_ship_none_left':self.seen.append(f"{t} {model_word(a)}의 모형 {'50개가 모두 쓰임: 누선으로' if a<4 else '24개가 모두 쓰임: 그 뒤 부대는 원작 병사로'} 보임")
        elif name=='scenario_editor_ship_marks':(self.rules if a else self.bad).append(f"{t} 새 배 진형 그림을 {'만듦' if a else '만들지 못함: 누선 그림으로 보임'}")
        elif name=='scenario_editor_ship_mark_wait':self.seen.append(f'{t} 새 배 진형 그림 {b:X}h: 누선 그림이 아직 없어 기다림(기록 종류 {a})')
        elif name=='scenario_editor_ship_mark':self.force.setdefault('화면에 나간 새 배 진형 그림',set()).add(ship_word(15+(a&15))+(' 테두리' if a&16 else ''))
        elif name=='scenario_editor_force_reborn':self.rules.append(f'{t} 세력 {a}에 다른 세력이 들어서 옛 배·깃발 설정을 지움')
        elif name=='foam_destroy':self.closed=True
        elif name.startswith('exception') or name.endswith(('_failed','_mismatch')) and name!='helm_failed':self.bad.append(f'{t} {name} {a} {b} {c}')
        return self.bad[n:]
def judge_ramp(lines,bad,good,seen):   # adjramp1226: the player's first eight armies each day - officer, the original's score, the charged score
    rows=[(t,k,v) for t,k,v in lines if k.startswith('adjacency_ramp')]
    if not rows:seen.append('인접 지역 효과 채우기: 기록 없음(꺼져 있음)');return
    for t,k,_ in rows:
        if k.endswith('_rejected'):bad.append(f'{t} 인접 지역 효과 채우기를 걸지 못함: {k}')
    days=[v for _,k,v in rows if k in ('adjacency_ramp_day','adjacency_ramp_filled')];last={};up=same=0
    for t,k,(who,limit,got) in rows:
        if k in ('adjacency_ramp_filled','adjacency_ramp_load'):last={}
        if k!='adjacency_ramp_army':continue
        if got>limit:bad.append(f'{t} 무장 {who}: 채운 점수 {got}가 원작 점수 {limit}보다 큼')
        if who in last and last[who][0]==limit:
            if got<last[who][1]:seen.append(f'{t} 무장 {who}: 채운 점수가 {last[who][1]}에서 {got}로 내려감(이웃 지역이 바뀌었으면 정상)')
            elif got>last[who][1]:up+=1
            elif got<limit:same+=1
        last[who]=(limit,got)
    if days:(good if up else seen).append(f'인접 지역 효과 채우기: 갱신 {len(days)}번(가장 오래 {max(v[2] for v in days)/1000:.2f}ms, 부대 최대 {max(v[0] for v in days)}개), 내 부대 점수가 오른 것 {up}번, 덜 찼는데 그대로 {same}번')
def judge_extra_tactics(lines,bad,good,seen):   # traits1227-9: did an officer ever use a tactic of 256..1255
    rolls=[v for _,k,v in lines if k=='tactic_roll' and v[0]==999]
    if rolls:(good if any(v[2]&1 for v in rolls) else seen).append(f'추가 번호의 새 전법: 판정 {len(rolls)}번, 발동 {sum(v[2]&1 for v in rolls)}번')
def judge_facing(lines,bad,good,seen):   # facing1228: fronts and what the side and the rear cost
    rows=[(k[len('scenario_editor_'):],v) for _,k,v in lines if k.startswith('scenario_editor_facing_')]
    if not rows:return
    if any(k=='facing_install' and v[0]&255!=4 for k,v in rows):bad.append('진형 방향 전투: 다른 모드가 같은 자리를 써서 켜지지 않았습니다')
    if any(k=='facing_install' and v[0]&255==4 and v[0]>>8&255!=4 for k,v in rows):bad.append('진형 방향 전투: 공격 칸을 지도에 칠하는 훅이 걸리지 않음')
    if any(k=='facing_install' and v[0]&255==4 and not v[0]>>16&1 for k,v in rows):bad.append('진형 방향 전투: 공격할 수 있는 자리에서 멈추는 훅이 걸리지 않음')
    if any(k=='facing_install' and v[0]&255==4 and not v[0]>>17&1 for k,v in rows):bad.append('진형 방향 전투: 최대 사거리에서 성벽을 치는 훅이 걸리지 않음')
    far=[v for k,v in rows if k=='facing_wall']
    if far:good.append(f'진형 방향 전투: 원작 사거리 밖에서 성·관문·시설을 때림 {len(far)}번(부대 {len({v[0]&511 for v in far})}, 가장 먼 거리 {max(v[0]>>17 for v in far)}칸)')
    walks=[v for k,v in rows if k=='facing_walk']
    if walks:   # formrules1228-11: a troop that stopped earlier than the original must have attacked from that very cell (both kinds of lines end after 400: what came later is not judged)
        said=[(k,v) for k,v in rows if k in ('facing_walk','facing_front')];full=[i for i,(k,_) in enumerate(said) if k=='facing_front'];ended=full[399] if len(full)>=400 else len(said)
        hit={(v[0]&511,v[1]>>16) for k,v in said if k=='facing_front' and v[0]>>12&63};stood=[(v[0]&511,v[1]>>16) for i,(k,v) in enumerate(said) if k=='facing_walk' and not v[0]>>10&1 and i<ended]
        idle_stop=[x for x in stood if x not in hit]
        good.append(f'진형 방향 전투: 공격 칸에 맞춰 일찍 멈춘 부대 {sum(not v[0]>>10&1 for v in walks)}번, 더 다가간 부대 {sum(v[0]>>10&1 for v in walks)}번; 판정한 {len(stood)}번 가운데 멈춘 칸에서 공격한 것 {len(stood)-len(idle_stop)}번')
        if idle_stop:seen.append('진형 방향 전투: 일찍 멈췄는데 그 칸에서 공격한 기록이 없는 부대 '+', '.join(f'{a}번 ({c%220}, {c//220})' for a,c in idle_stop[:8]))
    elif any(k=='facing_front' for k,_ in rows):seen.append('진형 방향 전투: 걷기가 원작과 달라진 부대가 이번 판에는 없었음')
    fronts=[v for k,v in rows if k=='facing_front'];hurts=[v for k,v in rows if k=='facing_hurt'];idle=[v for v in fronts if not v[0]>>12&63]
    wrong=[v for v in hurts for share,was,now in ((v[0]>>18,v[1]&0xFFFF,v[1]>>16),) if share!=100 and now!=max(1,was*share//100) and now>=was*share//100]
    if wrong:bad.append(f'진형 방향 전투: 옆·뒤 피해가 비율과 다른 줄 {len(wrong)}개')
    if fronts:good.append(f'진형 방향 전투: 방향을 정한 부대 {len({v[0]&511 for v in fronts})}, 옆·뒤 피해 {len(hurts)}번, 적을 보지만 공격 칸에 적이 없던 기록 {len(idle)}')
def judge_new_ground(lines,bad,good,seen):   # imjin1226-49/50: where duels are held on this map, and the places of new corps
    rows=[(t,k,v) for t,k,v in lines if k.startswith(('scenario_editor_duel_ground','scenario_editor_corps_places'))]
    if not rows:seen.append('일기토 자리·군단 신설 자리: 기록 없음(편집기가 꺼져 있거나 옛 판)');return
    for t,k,v in rows:
        if k.endswith('_refused'):bad.append(f'{t} 일기토 자리를 옮기지 못함: 원작 명령 {v[0]:X}이 다름')
        elif k.endswith('_hooks') and v[0]!=v[1]:bad.append(f'{t} 일기토 자리: {v[1]}곳 가운데 {v[0]}곳만 걸림')
        elif k.endswith('corps_places') and not (v[0] and v[1]):bad.append(f'{t} 군단 신설 자리 훅이 걸리지 않음 {v[0]}/{v[1]}')
    where=[(t,v[0]) for t,k,v in rows if k=='scenario_editor_duel_ground']
    if where:good.append('일기토 자리(열, 행): '+', '.join(f'{t} ({c%220}, {c//220})' for t,c in where[:8])+'; 원작은 (16, 34)')
LINKS={1:'진형 상한',2:'규모별 상한',3:'관직·명품 개성',4:'교역 특전',5:'세력 색',6:'새 성·관문',7:'세력 선택 건너뛰기',8:'시작 메뉴 줄',9:'땅 그림',10:'능력치 200',11:'개성 9칸'}
def judge_audit(rows,worlds,lines,bad,good,seen):   # audit1226: what the logs can say of local764..766 without the user's eyes
    links={v[0]:v[1] for _,k,v in lines if k=='scenario_editor_link'}   # the last word of each (0 = refused)
    if links:
        out=[LINKS.get(i,str(i)) for i,on in sorted(links.items()) if not on]
        (bad if out else good).append('편집기에 이어지지 않은 것: '+', '.join(out) if out else f'편집기의 연결 {len(links)}가지가 모두 이어짐')
    built=[(t,v) for t,k,v in lines if k=='group_board_command' and v[1]>>16]
    if built:good.append('배치판에서 받은 건설 명령: '+', '.join(f'{t} 무장 {v[0]} 시설 {v[1]>>16}' for t,v in built[:6]))
    elif any(k=='group_board_open' for _,k,_ in lines):seen.append('여러 부대 이동을 열었지만 건설 명령은 받지 않음(건설을 누르지 않았거나 목록에서 고르지 못함)')
    for i,(at,what) in enumerate(worlds):   # 간웅: the game ended by itself at the second 순
        if what!='편집 시나리오':continue
        end=worlds[i+1][0] if i+1<len(worlds) else '99';days=sorted({x['day']//10 for x in rows if at<=x['t']<end and x.get('day')});on=days[-1]-days[0] if days else 0
        if on==1:seen.append(f'{at} 편집 시나리오가 한 순 뒤에 끝남: 「천하통일」 화면이 나왔으면 이상, 직접 나갔으면 정상')
        elif on>1:good.append(f'{at} 편집 시나리오가 {on}순 이어짐')
    one=[(t,v) for t,k,v in lines if k=='scenario_editor_picture_made']   # local766: pictures made in the editor
    for ok,to in ((1,good),(0,bad)):
        some=[f'{t} {(v[0]&0xFFFFFF)}번 → 추가 그림 {v[1]}' for t,v in one if bool(v[1])==bool(ok)]
        if some:to.append(('편집기에서 만든 그림: ' if ok else '편집기에서 그림을 만들지 못함: ')+', '.join(some[:6]))
    for t,k,v in lines:
        if k=='scenario_editor_pictures_made':(good if v[0]==v[1] else bad).append(f'{t} 여러 명 한꺼번에: 그림 {v[0]}장 가운데 {v[1]}장을 만듦')
        elif k=='scenario_editor_pictures_tidied':(good if v[0]==v[1] else bad).append(f'{t} 안 쓰는 얼굴 {v[0]}장 가운데 {v[1]}장을 치움')
        elif k=='scenario_editor_paste_failed':bad.append(f'{t} 편집기: 그림을 읽는 일이 중간에 멈춤')
        elif k=='ambush_load_late':good.append(f'{t} 게임 도중 켠 매복이 세이브의 기록을 되살림: 준비 {v[0]}, 부대 {v[2]}')
    went={v[0] for _,k,v in lines if k in ('helm_launch','helm_target')};none=sum(k=='helm_no_target' for _,k,_ in lines);stuck=sum(k=='helm_stuck_return' for _,k,_ in lines)
    if went or none or stuck:(seen if none+stuck>len(went) else good).append(f'조타 요격: 목표를 잡은 부대 {len(went)}개, 칠 곳을 찾지 못함 {none}번, 막혀서 돌아감 {stuck}번')
def judge_redesign(lines,bad,good,seen):   # edui1227: the redesigned editor, what its logs can say without the user's eyes
    of=lambda name:[(t,v) for t,k,v in lines if k=='scenario_editor_'+name]
    for t,v in of('sortie_install'):(good if v[1] else bad).append(f"{t} 출진 화면에 보일 개성 훅이 {'걸림' if v[1] else '걸리지 않음: 원작대로 나옴'}")
    said=of('sortie_said')
    if said:good.append('출진 화면이 물은 개성 가운데 편집기가 답을 바꾼 것: '+', '.join(f"{v[0]}번 {'보임' if v[1] else '숨김'}" for _,v in said[:10]))
    for t,v in of('face_windows'):(good if v[0]>=30 and v[1] else bad).append(f'{t} 얼굴 맞추기의 원작 창: 그림 파일 {v[0]}개(30개여야 함), 글씨 {v[1]}')
    for t,v in of('picture_unkept'):bad.append(f'{t} 그림 {v[0]:X}의 원본이나 틀을 남기지 못함(자리 {v[1]}): 다시 맞추기가 옛 세 장을 보임')
    again=of('picture_again')
    if again:good.append(f'얼굴 다시 맞추기를 {len(again)}번 염')
    for t,v in of('view_unsaved'):bad.append(f'{t} 편집기 화면 설정을 저장하지 못함(오류 {v[0]})')
    where={}   # the labels of cities (chip) and of towns and ports (town): the place its name ends, as the game drew it. bit 10 of a = taken from the game's own label
    for name in ('chip_label','town_label'):
        for _,v in of(name):where.setdefault(name,{})[v[0]&511]=bool(v[0]&1024)
    for name,places in where.items():
        guessed=sum(not ok for ok in places.values());(seen if guessed*2>len(places) else good).append(f"{'성·관문' if name[0]=='c' else '마을·항구'} 이름표 옆 숫자: {len(places)}곳 가운데 {len(places)-guessed}곳이 원작 이름표에서 자리를 받음")
    for t,v in of('duel_view'):(good if v[0]<40 or v[0]==86 else bad).append(f'{t} 일기토 자리에서 땅이 가리는 정도 {v[0]}(40보다 작으면 좋음, 유럽은 86), 살핀 자리 {v[1]>>16}곳')
    moved=[('무장 놓기','drag_put'),('깃발 놓기','drag_flag'),('개성·전법·명품 주기','drag_give'),('여러 거점의 숫자를 한 번에','places_many')]
    done=[f'{word} {len(of(name))}번' for word,name in moved if of(name)]
    if done:good.append('편집기에서 한 일: '+', '.join(done))
def judge(folder,code=None,notes=None):
    j=Judge()
    for e in events(folder):j.line(*e)
    rows=[json.loads(x) for x in (folder/'watch.jsonl').read_text('utf-8').splitlines()];good=[]
    good+=j.rules
    if j.tribes:good.append('이민족 규칙이 쓰임: '+', '.join(f"{f}의 {['회복','출진 굴림','반응 굴림'][k] if k<3 else k} {len(v)}번(값 {min(v)}~{max(v)})" for (f,k),v in sorted(j.tribes.items())))
    for k,v in j.force.items():good.append(f"{k}: {', '.join(sorted(v))}")
    for k,v in j.audit.items():j.seen.append(f"{k} {len(v)}건: {', '.join(v[:8])}")
    if {ship_word(n) for n in (15,16,17,18)}&j.force.get('물 위에서 모형을 고른 배',set()) and '화면에 나간 새 배 진형 그림' not in j.force:j.bad.append('새 배가 물에 나왔는데 새 진형 그림이 화면에 나간 기록이 없음: 깃발에 누선 그림이 보임')
    if '칸' in j.ships:
        got,full=j.ships.get('loaded',{}),j.ships.get('filled',{});late=[ship_word(15+k) for k in range(4) if k not in full]
        (j.bad if late and got else j.seen if late else good).append(f"배 모형 칸 {j.ships['칸'][1]}개를 {j.ships['칸'][0]}에 만듦, 첫 모형 {min(got.values(),default='없음')}, 마지막 모형 {max(full.values(),default='없음')}"+(f", 50개를 다 읽지 못한 배 {'·'.join(late)}" if late else ''))
    if j.months:good.append('달마다 세력/거점/부대/현역: '+' → '.join('/'.join(map(str,x[1:])) for x in ([j.months[0]]+j.months[len(j.months)//3::max(1,len(j.months)//3)][:3])))
    many={k:v for k,v in j.roads.items() if len(v)>1 and v[-1][1]>1}
    if j.roads:good.append(f"군세마다 다른 길: 목표를 받은 군세 {sum(map(len,j.roads.values()))}개, 길을 바꿔 준 군세 {sum(x[2] for v in j.roads.values() for x in v)}개; 둘 이상 떠난 곳 "+(', '.join(f"지역 {a}→{b} 길 {'·'.join(str(x[0]) for x in v)}" for (a,b),v in sorted(many.items(),key=lambda i:-len(i[1]))[:8]) or '없음'))
    for (a,b),v in many.items():
        if len(v)>=4 and len({x[0] for x in v})==1:j.bad.append(f'지역 {a}→{b}: 군세 {len(v)}개가 모두 같은 길로 감(고를 길 {v[-1][1]}개)')
    if hasattr(j,'years'):good.append(f'화면 연도: 안쪽 {j.years[0]}년을 {j.years[0]+j.years[1]}년으로 보임')
    if j.trees and not any('땅에서' in x for x in j.bad):good.append('나무: 뜬 것 없음 ('+', '.join(f'{t} {a}그루' for t,a,_ in j.trees)+')')
    if not j.trees:j.seen.append('나무 점검 기록이 없음(지도를 크게 바꾼 게임을 시작하지 않았거나 점검 전에 나감)')
    if j.edited and not any(a for _,a,_ in j.backdrop):j.seen.append('편집 시나리오를 시작했지만 둘레 그림이 바뀐 기록이 없음(작은 편집이면 정상)')
    if not j.captured:j.bad.append('시작 전 화면의 둘레 그림을 찾지 못함: 훅보다 먼저 만들어졌거나 그림의 모양이 다름')
    if j.backdrop:good.append('둘레 그림: '+', '.join(f"{t} {'시나리오의 그림' if b==2 else '프리셋 둘레' if b else '종이' if a else '원작'}" for t,a,b in j.backdrop))
    for k,s in sorted(j.parts.items()):j.seen.append(f"{k}: {' / '.join(f'{x:.0f}' for x in s)} ms")
    for t,s in j.steps:
        if len(s)>3:j.seen.append(f"{t} 편집 시나리오를 읽은 시간 {sum(s):.0f} ms (원작 {s[0]:.0f}, 그 뒤 단계 {' / '.join(f'{x:.0f}' for x in s[1:])})")
    if j.stalls:
        s=sorted(j.stalls,reverse=True);j.seen.append(f'1초 넘게 멈춘 화면 {len(s)}번: '+', '.join(f'{t} {a/1000:.1f}초' for a,t in s[:8]))
        for a,t in s[:5]:
            if w:=beside(rows,t,a):j.seen.append(f'  {t} 멈춘 동안: {w}')
    else:good.append('1초 넘게 멈춘 화면 없음')
    run=longest=0;when=''
    for x in rows:
        run=run+1 if x.get('hung') else 0
        if run>longest:longest,when=run,x['t']
    if longest:j.bad.append(f'{when}까지 윈도우가 「응답 없음」으로 본 시간 약 {longest+5}초')
    maps=[(x['t'],x['kept'],load(folder/x['kept'])) for x in rows if x.get('kept') and (folder/x['kept']).exists()]
    maps=[m for m in maps if len(set(m[2][0]))>3]   # not the empty one before a scenario is read
    base=load(ORIGINAL)[0] if ORIGINAL.exists() else None
    if maps and not base:j.seen.append('원작 지도 기준 파일이 없어 지도가 원작대로인지 판정 못 함')
    for t,name,(land,_) in maps if base else ():   # the shipped map was the same to the byte in every run
        state='원작'
        for at,what in j.worlds:
            if at<=t:state=what
        n=len(differ(base,land));say=f'{t} {state} 지도({name}): 원작과 다른 칸 {n}'
        if state=='원작' and n:j.bad.append(say+' → 고친 지형이 원작에 남음')
        elif state=='편집 중':j.seen.append(say+' (편집 창을 열어 판정 못 함)')
        else:good.append(say)
    judge_ramp(list(events(folder)),j.bad,good,j.seen);judge_new_ground(list(events(folder)),j.bad,good,j.seen);judge_redesign(list(events(folder)),j.bad,good,j.seen);judge_audit(rows,j.worlds,list(events(folder)),j.bad,good,j.seen);judge_turns(rows,j.worlds,good,j.seen);judge_provinces(rows,j.worlds,j.bad,good,j.seen);judge_scenery(rows,j.worlds,j.bad,good,j.seen);judge_ships(rows,j.worlds,j.bad,good,j.seen)
    judge_facing(list(events(folder)),j.bad,good,j.seen);judge_extra_tactics(list(events(folder)),j.bad,good,j.seen)
    check={'의형제':[]};judge_officers(rows,j.worlds,j.bad,good,j.seen,check)
    if rows:good.append(f"메모리(약속된 양): 처음 {rows[0]['commit_mb']} MB, 최대 {max(x['commit_mb'] for x in rows)} MB, 끝 {rows[-1]['commit_mb']} MB")
    if notes:j.bad.append(f'모드가 실패 기록을 남김(fail_notes.txt): {notes}')
    if code not in (None,0,259):j.bad.append(f'게임이 비정상으로 끝남: 종료 코드 {code:#x}')
    elif not j.closed:j.seen.append('정상 종료 표시(foam_destroy)가 기록에 없음')
    def mark(ok,wrong):return '이상' if wrong else '확인됨' if ok else '아직 안 해 봄'
    (cut,no_cut),(word,no_word)=j.shown['컷인'],j.shown['글씨'];stand=sum('대신 나옴' in x or '그림이 없는 얼굴' in x or '쓰지 않음' in x for x in j.bad)
    table=['이번 판 확인표',f'  1. 전법 컷인: {mark(cut,no_cut)} (나옴 {cut}, 안 나옴 {no_cut})',f'  2. 전법 글씨: {mark(word,no_word)} (나옴 {word}, 안 나옴 {no_word})',
        f"  3. 의형제 새로 맺기: {mark(j.oaths and check['의형제'],0)} (맺은 횟수 {j.oaths}, 메모리에서 본 한 명이 죽은 뒤의 새 의형제 {', '.join(check['의형제']) or '없음'})",
        f'  4. 시나리오 그림: {mark(j.taken and j.written,stand)} (고른 횟수 {j.taken}, 저장 {j.written}번, 다른 그림으로 바뀐 것 {stand}건)']
    text='\n'.join(table+[f'이상 {len(j.bad)}건']+['  ! '+x for x in j.bad]+['볼 것']+['  ? '+x for x in j.seen]+['괜찮음']+['  - '+x for x in good])+'\n'
    (folder/'verdict.txt').write_text(text,encoding='utf-8');return text
def clock_text(first):   # the hours go on past midnight (24:10:00): the judge puts the times in order
    n=time.localtime();return f"{(datetime.date(*n[:3])-first).days*24+n.tm_hour:02}:{n.tm_min:02}:{n.tm_sec:02}"
def main():
    p=argparse.ArgumentParser(description=__doc__.split('\n')[0]);p.add_argument('--minutes',type=float,default=90);p.add_argument('--again',action='store_true',help='wait for the next game when one is closed');p.add_argument('--compare',nargs=2);p.add_argument('--judge');p.add_argument('--go-on',help='the folder of a recording that broke off: the same game is still running');o=p.parse_args()
    if o.compare:
        (t0,r0),(t1,r1)=map(load,o.compare);t=differ(t0,t1);r=differ(r0,r1) if r0 and r1 else None
        print(json.dumps({'terrain_cells':len(t),'first':[(i%220,i//220,t0[i],t1[i]) for i in t[:12]],'tree_bytes':None if r is None else len(r),'tree_first':[(i%1024,i//1024) for i in (r or [])[:12]]},ensure_ascii=False));return
    if o.judge:print(judge(Path(o.judge)));return
    end=time.monotonic()+o.minutes*60
    go_on=o.go_on and Path(o.go_on)
    if go_on and not find():raise SystemExit('이어 볼 게임이 떠 있지 않습니다.')
    if go_on and not (watch(end,go_on) and o.again):return
    while watch(end) and o.again and time.monotonic()<end:pass
def watch(end,before=None):   # one game from its start to its end; None = no game came
    print('게임을 기다립니다.',flush=True)
    while not (pid:=find()):
        if time.monotonic()>end:print('게임이 켜지지 않아 끝냅니다.');return
        time.sleep(1)
    out=P/'build/development/game_watch'/time.strftime('%m%d_%H%M%S');out.mkdir(parents=True);g=Game(pid);print(f'게임 {pid}, 기록 {out}',flush=True)
    logs=[[Path(san14_paths.game_root())/n,None,b''] for n in ('SAN14_AITactics.log','SAN14_CombatAI.log')];notes=Path(san14_paths.game_root())/'AI_TacticsMod/data/fail_notes.txt';noted=notes.stat().st_size if notes.exists() else 0;live=Judge();window=looked=0;lines=(out/'log.txt').open('w',encoding='utf-8')
    version,warn=game_check.installed();board=game_check.Board(version);told=0;print('설치된 판 '+version+''.join('\n! '+x for x in warn),flush=True)
    if before:   # what was recorded, then the log from its last line on
        done=[json.loads(x) for x in (before/'watch.jsonl').read_text('utf-8').splitlines() if x.endswith('}')];board.replay(list(events(before)),done);board.judge_all();raw=logs[0][0].read_bytes()
        tail_line=next((x.split(' ',1)[1].encode('utf-8') for x in reversed((before/'log.txt').read_text('utf-8').splitlines()) if ' terrain_' in x or ' adjacency' in x),b'');i=raw.rfind(tail_line) if tail_line else -1
        if i>=0:logs[0][1]=i+len(tail_line)
        print(f"앞 기록 {len(done)}줄을 이어 받음, 로그는 {'끊긴 곳' if i>=0 else '지금'}부터",flush=True)
    day=0;ships=None;first=datetime.date.today();old_t=old_r=None;kept=(None,None);still=0;world=0;count=0;cpu=g.cpu();clock=time.monotonic();others=Others(pid)
    with (out/'watch.jsonl').open('w',encoding='utf-8') as f:
        while g.alive() and time.monotonic()<end:
            time.sleep(1)
            if not g.base:
                g.base=image(pid);continue
            now=time.monotonic();c=g.cpu();work,page=g.memory();row={'t':clock_text(first),'cpu':round((c-cpu)/(now-clock)*100),'mb':work,'commit_mb':page};cpu,clock=c,now;row.update(others.row());day and row.update(day=day)
            w,t=g.terrain();row['map']=bool(t);r=g.tree_map() if t else None
            if w!=world:row['world']=hex(w);world=w
            if w:row['provinces']=g.provinces(w)
            if w and t and now-looked>=5:
                looked=now;view=g.scenery(w);row['state']=game_check.state(g,w)
                if view:row['scenery']=view
                folk=g.officers(w)
                if folk:row['officers']=folk
                row['troops']=g.troops(w);fleet,afloat=g.ships(w,t)
                if (fleet,afloat)!=ships:ships=(fleet,afloat);row.update(ships=fleet,afloat=afloat)
            if t and old_t and t!=old_t:row['terrain_changed']=len(differ(old_t,t))
            if r and old_r and r!=old_r:row['tree_changed']=len(differ(old_r,r))
            still=0 if (t!=old_t or r!=old_r) else still+1;old_t,old_r=t,r
            if t and still==3 and (t,r)!=kept:
                (out/f'map_{count:02}.bin').write_bytes(zlib.compress(t+(r or b''),1));row['kept']=f'map_{count:02}.bin';count+=1;kept=(t,r)
            if not window:window=window_of(pid)
            elif U.IsHungAppWindow(window):row['hung']=True
            row['trees']=bool(r);row['read_ms']=round((time.monotonic()-now)*1000);f.write(json.dumps(row)+'\n');f.flush();board.row(row)
            for one in logs:
              try:
                path,at,tail=one;size=path.stat().st_size
                if at is None or size<at:at=0 if at is not None or time.time()-path.stat().st_ctime<120 else size;tail=b''
                with path.open('rb') as l:l.seek(at);new=l.read();at+=len(new)
                parts=(tail+new).split(b'\n');tail=parts.pop();one[1:]=at,tail
                if one is logs[0] and (dated:=re.findall(rb' day=(\d+) ',b'\n'.join(parts[-400:]))):day=int(dated[-1])
                for x in parts:
                    x=x.decode('utf-8','replace')
                    if heard(x,one is logs[1]):
                        lines.write(row['t']+' '+x.rstrip()+'\n');e=parse(row['t']+' '+x)
                        if e:board.event(*e)
                        for bad in live.line(*e) if e else ():print('! '+bad,flush=True)
                lines.flush()
              except OSError:pass
            if now-told>=5:
                told=now
                try:
                    for x in board.tick():print(x,flush=True)
                except OSError as x:print('확인표를 쓰지 못함:',x,flush=True)   # the document or the page is open elsewhere: the next time
    lines.close();code=W.DWORD();k.GetExitCodeProcess(g.h,C.byref(code))
    more=notes.read_bytes()[noted if notes.stat().st_size>=noted else 0:].decode('utf-8','replace').strip() if notes.exists() else ''
    end_word=board.close(code.value);print(f'끝냈습니다. 지도 {count}장, {out}\n'+(end_word+'\n' if end_word else '')+judge(out,code.value,more),flush=True);return True
if __name__=='__main__':main()
