"""The list of things to see in the game, judged while the game runs (user 2026-12-27 「모든걸 아우를 수 있는 감시기 하나 설계해」).

watch_game.py records and calls this file; nothing here is started by hand but the two lines below. The list itself is the user's document
(C:/SAN14Dev/게임확인_v19.1부터.md): its numbers are the keys of JUDGES here, and tests/game_check_test.py keeps the two the same.
  python -X utf8 tools/game_check.py --show                       where every number stands
  python -X utf8 tools/game_check.py --tool 5-1 적벽 앞의 강…     what a tool found, with the tool
  python -X utf8 tools/game_check.py --mark 1-3 ok 평지에 섬         what the user said (ok | bad | clear)

Five answers: tool = a tool read it in the files, the original's machine code or the restored engine (--tool; nobody has seen it on the screen); ok = the thing was done in the game and the record says it is right; eye = it was done and the record has nothing against it, the
rest is for the eyes; bad = the record is against it; nothing = not done yet. That nothing went wrong is never an ok by itself.
Kept over many runs in 게임확인_기록/checks.json; the page to look at beside the game is 게임확인_지금.html, the column 결과 of the document is filled too."""
import argparse,html,json,re,struct,sys,time
from collections import Counter
from pathlib import Path
P=Path(__file__).resolve().parents[1];HOME=P.parent
DOC,PAGE,KEPT=HOME/'게임확인_v19.1부터.md',HOME/'게임확인_지금.html',HOME/'게임확인_기록/checks.json'
def hook_totals():   # (entries, calls, columns of lists) of the formations' reading, counted in the source: the numbers grow with it
    s=(P/'src/scenario_editor_ship_hooks.inl').read_text(encoding='utf-8');part=lambda name:s.split(f'static {name}[]={{',1)[1].split('\n};',1)[0]
    return len(re.findall(r'\{GA_\w+,\{',part('Entry entries'))),len(re.findall(r'\{GA_\w+,GA_\w+,',part('Site sites'))),len(re.findall(r'\{GA_\w+,GA_\w+,',part('Slot slots')))
WORD={'ok':'됨','tool':'도구로 확인','eye':'눈으로 확인','bad':'이상'}
# ---- what is read of the world besides watch_game's own (San14Library docs/orig/structs.md 3.7..3.10; the readers are tested on two worlds of the restored engine)
def text(b):return b.decode('utf-16le','replace').split('\0')[0]
def state(g,world):
    q=lambda table,n:struct.unpack('<%dQ'%n,b) if (b:=g.read(world+table,8*n)) else ()
    info=g.read(g.q(world+0x871E8),0x48)
    if not info:return None
    year,month,day=struct.unpack_from('<HBB',info,0x34);out={'name':text(info[0x10:0x22]),'date':[year,month,day],'me':info[0x3A],'forces':{},'corps':{},'cities':{}}
    if not 1<=month<=12 or not 1<=day<=31:return None
    people=world+0x158
    for n,a in enumerate(q(0xDF30,52)):
        b=g.read(a,0x12) if n and a else None;ruler=struct.unpack_from('<H',b,0x10)[0] if b else 0
        if ruler:
            p=g.read(g.q(people+8*ruler),0x30) if ruler<=6000 else None
            out['forces'][str(n)]=text(p[0x12:0x20])+text(p[0x20:0x2E]) if p else '?'
    for n,a in enumerate(q(0xE0D0,52)):
        b=g.read(a,0x14) if n and a else None
        if b and str(b[0x10]) in out['forces']:out['corps'][str(n)]=[b[0x10],b[0x11],struct.unpack_from('<H',b,0x12)[0]]
    for n,a in enumerate(q(0xDD38,52)):   # 1..51; a new city (62..) stands outside this table, and a gate keeps the corps of its old owner: neither is judged
        b=g.read(a,0x50) if n and a else None
        if b:out['cities'][str(n)]=[text(b[0x12:0x2E]),b[0x30]]
    return out if out['forces'] and out['cities'] else None
def sun(s):y,m,d=s['date'];return y*36+(m-1)*3+min(2,(d-1)//10)
def owner(s,city):c=s['corps'].get(str(city[1]));return c[0] if c else 0
def corps_of(s,force):return [c for c in s['corps'].values() if c[0]==force]
def many(s):return sorted((n for f,n in Counter(c[0] for c in s['corps'].values()).items() if n>1 and f<46),reverse=True)
class Segment:
    """One world, from its start or load to the next one."""
    def __init__(self,kind,at):self.kind,self.at=kind,at;self.first=self.last=self.seen=None;self.moves=[];self.troops={};self.fronts=[];self.looks={True:0,False:0};self.far=0;self.siege={};self.stood={};self.hits={};self.stalls=[];self.choked=[];self.crash=False;self.before=[];self.days=[];self.ships={};self.supply=0;self.hung=0;self.falls=[];self.trips={};self.gone=self.back=0;self.given={}
    @property
    def name(self):return self.last['name'] if self.last else ''
    @property
    def on(self):return sun(self.last)-sun(self.first) if self.first else 0
    def take(self,s):
        if s!=self.seen:self.seen=s;return   # the same twice: not a world on its way in or out
        if self.last and (s['name']!=self.last['name'] or sun(s)<sun(self.last)):return
        was=self.last;self.first=self.first or s;self.last=s;self.days=(self.days+[s])[-400:]
        if not was or was is s:return
        mine,then=corps_of(s,s['me']),corps_of(was,s['me'])
        if len(mine)>len(then):self.moves.append('신설')
        if len(mine)<len(then) and sun(s)==sun(was):self.moves.append('합침')
        if sun(s)==sun(was) and len(mine)==len(then)>1 and any(c[1]!=was['cities'].get(n,c)[1] and owner(s,c)==s['me']==owner(was,was['cities'].get(n,c)) for n,c in s['cities'].items()):self.moves.append('편제')
        gone=Counter(owner(s,c) for n,c in s['cities'].items() if owner(s,c) and n in was['cities'] and owner(was,was['cities'][n])!=owner(s,c))
        for f,n in gone.items():
            if n>=3:self.falls.append(f"{'/'.join(map(str,s['date']))} {s['forces'].get(str(f),f)} 세력이 도시 {n}곳을 한꺼번에 얻음")
    def trip(self,name,v,day):   # a troop sent to a base, and its order to go home: gone = all that were sent, back = home on the day it left
        if name!='retake_done_return':self.trips[v[1]]=day;self.gone+=1
        elif self.trips.pop(v[0],None)==day:self.back+=1
    def got(self,name,ok=lambda v:True):return [v for v in self.hits.get(name,()) if ok(v)]
# ---- the judges: segment -> None (not done yet) | (answer, words)
def runs(n):
    def f(s):
        if s.crash:return 'bad',f'{s.on}순 뒤에 비정상으로 끝남'
        if s.hung>30:return 'bad',f'「응답 없음」이 {s.hung}초 이어짐'
        return ('ok',f'{s.on}순 진행, 튕김 없음') if s.on>=n else None
    return f
def counts(*want):
    def f(s):
        if s.kind!='편집 시나리오':return
        have=many(s.first);return ('ok' if have==list(want) else 'bad',f"군단이 둘 이상인 세력의 군단 수 {have or '없음'}"+('' if have==list(want) else f', 기대 {list(want)}'))
    return f
def forces(after,*want):
    def f(s):
        if s.kind!='편집 시나리오' or s.on<after:return
        have=set(s.last['forces'].values())|set(s.first['forces'].values());out=[w for w in want if w not in have]
        return ('bad','없는 세력: '+', '.join(out)) if out else ('ok',', '.join(want)+' 세력이 있음')
    return f
def empty(*want):
    def f(s):
        if s.kind!='편집 시나리오':return
        have={c[0]:owner(s.first,c) for c in s.first['cities'].values()};held=[w for w in want if have.get(w)];unread=[w for w in want if w not in have]
        if held:return 'bad','주인이 있음: '+', '.join(f"{w}({s.first['forces'].get(str(have[w]))})" for w in held)
        return ('eye','감시기가 읽지 못하는 성(새 성이나 관문): '+', '.join(unread)+(', 나머지는 빔' if len(unread)<len(want) else '')) if unread else ('ok',', '.join(want)+'에 주인이 없음')
    return f
def together(*fs):   # the worst word of several, and nothing while any of them has not been done
    def f(s):
        got=[x(s) for x in fs]
        if any(x and x[0]=='bad' for x in got):return 'bad','; '.join(x[1] for x in got if x and x[0]=='bad')
        if all(got):return ('eye' if any(x[0]=='eye' for x in got) else 'ok'),'; '.join(x[1] for x in got)
    return f
def then_eye(f):   # the record can say no, the eyes say yes
    def g(s):r=f(s);return r if not r or r[0]=='bad' else ('eye',r[1])
    return g
def corps_new(s):
    if '신설' in s.moves:return ('bad','군단을 새로 만든 뒤 튕김') if s.crash else ('ok','군단을 새로 만들었고 튕기지 않음')
def corps_edit(s):
    if '편제' in s.moves:return ('bad','성을 옮긴 뒤 튕김') if s.crash else ('ok','성의 군단이 바뀌었고 튕기지 않음')
def corps_join(s):
    if '합침' in s.moves:return ('bad','합친 뒤 튕김') if s.crash else ('ok','내 군단 하나가 줄었고 튕기지 않음')
def duel(s):
    ground=s.got('scenario_editor_duel_ground');fought=s.got('duel_manual_begin')+s.got('duel_multi_entry')+s.got('duel_cam_start')
    if s.got('scenario_editor_duel_ground_refused'):return 'bad','일기토 자리를 옮기지 못함'
    if not fought:return
    if s.crash:return 'bad','일기토를 본 판이 튕김'
    if not ground:return ('eye','일기토를 봄. 자리를 옮긴 기록은 없음') if s.kind=='원작' else ('bad','일기토를 봤지만 자리를 옮긴 기록이 없음')
    c=ground[-1][0];return 'eye',f'일기토를 봄. 자리는 ({c%220}, {c//220})'
def saved(s):
    a=s.first;same=[b for b in s.before if a and all(a[k]==b[k] for k in ('name','date','me'))] if s.kind in ('편집 세이브','원작') else []
    if not same:return   # another day than any that was watched: nothing to hold it against
    if not any(b['corps']==a['corps'] and b['cities']==a['cities'] for b in same):   # the player may have gone on after saving, on the same day
        b=same[-1];off=[c[0] for n,c in a['cities'].items() if b['cities'].get(n)!=c]
        return 'eye',f"같은 날에 본 것과 군단이 {'같음' if a['corps']==b['corps'] else '다름'}, 소속이 다른 도시 {', '.join(off) or '없음'} (저장한 뒤에 바꿨으면 정상)"
    return 'ok',f"저장 전과 군단 {len(a['corps'])}개, 도시 {len(a['cities'])}곳이 모두 같음"
def shown(*ships):
    def f(s):
        if any((v[0]>>8&255)<hook_totals()[1] for v in s.got('scenario_editor_ships_install',lambda v:v[1])):return 'bad','배 그림의 훅이 다 걸리지 않음(%d곳 가운데 %d곳)'%(hook_totals()[1],s.got('scenario_editor_ships_install')[-1][0]>>8&255)
        out={v[0]&255 for v in s.got('scenario_editor_ship_shown')};have=[n for n in ships if n in out]
        if s.got('scenario_editor_ship_missing') :return 'bad','새 배의 모형을 읽지 못함'
        if have:return 'eye','물 위에 나온 배: '+', '.join({15:'판옥선',16:'거북선',17:'안택선',18:'세키부네'}[n] for n in have)
    return f
def supply(s):
    if s.supply:return ('ok','물에 나온 수송 부대가 원작 수송선 번호임') if s.supply>0 else ('bad','수송 부대가 다른 배 번호를 가짐')
def ramp_up(s):
    up=0;last={}
    for who,limit,got in s.got('adjacency_ramp_army'):
        if got>limit:return 'bad',f'채운 점수 {got}가 원작 점수 {limit}보다 큼'
        up+=who in last and last[who][0]==limit and got>last[who][1];last[who]=(limit,got)
    if up:return 'ok',f'내 부대의 점수가 오른 것 {up}번'
def ramp_drop(s):
    last={};n=0
    for who,limit,got in s.got('adjacency_ramp_army'):n+=who in last and last[who][0]!=limit and 0<got<last[who][1];last[who]=(limit,got)
    if n:return 'ok',f'이웃 지역이 바뀐 부대의 점수가 일부만 빠짐 {n}번'
def ramp_load(s):
    v=s.got('adjacency_ramp_load')
    if v and ('세이브' in s.kind or s.kind=='원작'):return ('ok',f'저장된 진행 {v[-1][1]}바이트를 읽음') if v[-1][0] else None   # no record beside the save: an older save
def ramp_time(s):
    v=s.got('adjacency_ramp_day',lambda v:v[0]>=100)
    if v:t=max(x[2] for x in v)/1000;return ('ok' if t<5 else 'bad'),f'부대 {max(x[0] for x in v)}개일 때 하루 계산에 가장 오래 {t:.2f} ms'
def stalls(s):
    if s.kind!='편집 시나리오' or s.on<1:return
    float_=s.got('terrain_trees_height',lambda v:v[0]>20);rock=s.got('terrain_rocks_left',lambda v:v[0])
    if float_ or rock:return 'bad',f'뜬 나무 {max((v[0] for v in float_),default=0)}그루, 남은 바위 {max((v[0] for v in rock),default=0)}개'
    long=[a for a in s.stalls if a>=1000];return ('bad',f'1초 넘게 멈춤 {len(long)}번, 가장 길게 {max(long)/1000:.1f}초') if long else ('eye','1초 넘게 멈춘 적 없음, 뜬 나무와 남은 바위 없음'+(f'. 다른 프로그램이 CPU를 다 쓰던 때의 멈춤 {len(s.choked)}번은 세지 않음' if s.choked else ''))
def event(name,good=lambda v:True,words='기록이 있음',answer='ok',wrong=None):
    def f(s):
        if wrong and (r:=wrong(s)):return 'bad',r
        if s.got(name,good):return answer,words
    return f
def backdrop(s):
    v=s.got('start_backdrop')
    if any(x[2] for x in v):return 'bad','시나리오에 담긴 둘레 그림을 읽지 못함'
    if any(x[1]==2 for x in v):return 'eye','시나리오에 담긴 둘레 그림을 화면에 냄'
def cut(s):
    v=s.got('scenario_editor_cut_made')
    if v:return ('ok','고른 그림으로 컷인을 만듦') if all(x[1] for x in v) else ('bad','컷인 그림이 안 나옴(회색 칸)')
def tribe_city(s):
    if s.on<10:return
    c=[c for c in s.last['cities'].values() if c[0]=='상주']
    if c:return ('ok',f'{s.on}순 뒤에도 의병의 성임') if 46<=owner(s.last,c[0])<=50 else ('bad','상주의 주인이 의병이 아님')
def old_save(s):
    if s.kind!='편집 세이브' or not s.name:return
    if s.crash:return 'bad','불러온 뒤 튕김'
    if s.on>=3:return 'eye',f'불러온 뒤 {s.on}순 진행, 튕김 없음. 전에 하던 세이브인지와 이름, 깃발은 눈으로'
def helm(s):
    n=len({v[0] for v in s.got('helm_launch')+s.got('helm_target')});no=len(s.got('helm_no_target'))
    if n:return 'eye',f'조타 부대 {n}개가 칠 곳을 잡음, 찾지 못함 {no}번'
def errands(s):   # gamecheck1227-9: 121 of 254 went home on the day they left; a troop that finds its work done within the day is right
    rest=len(s.got('retake_no_work'))
    if s.gone<20:return ('eye',f'거점으로 나간 부대가 {s.gone}번뿐이고 쉬게 한 것이 {rest}번. 지킬 곳에 안 나오는지 눈으로') if rest>=60 else None
    part=s.back*100//s.gone;return 'bad' if part>20 else 'ok' if part<=10 else 'eye',f'거점으로 나간 부대 {s.gone}번 가운데 그날 돌아온 것 {s.back}번({part}%), 빈손으로 온 뒤 쉬게 한 것 {rest}번'
def helm_far(s):   # gamecheck1227-10: 시상 (28) stands far from its water. army = the region; value = troop | castle<<16, or castle | why<<8 (3 no way)
    n=len(s.got('helm_departed',lambda v:v[1]>>16==28));no=len(s.got('helm_failed',lambda v:v[1]&255==28 and v[1]>>8&255==3))
    low=[v[2] for v in s.got('departure_garrison',lambda v:v[0]>>16 in(1,2)) if v[2]<6000]   # gamecheck1227-19: 1 watch ship, 2 ring ship; 6,000 stay
    if low:return 'bad',f'조타 부대가 나간 뒤 성 병사가 6,000명보다 적음 {len(low)}번(가장 적게 {min(low)}명)'
    n+=len(s.got('helm_ring_departed',lambda v:v[1]>>16==28))
    if n:return 'eye',f'시상에서 조타 부대가 {n}번 나감, 길이 없어 못 나감 {no}번'
    if no>=3:return 'bad',f'시상의 조타 부대가 길이 없어 {no}번 못 나감'
    return helm(s)
def reward(s):
    if s.got('auto_reward_turn',lambda v:v[1]):return 'eye','포상 위임이 돌았음. 받은 차례는 눈으로'
def built(s):
    if s.got('group_board_command',lambda v:v[1]>>16):return 'eye','배치판이 건설 명령을 받음. 목록이 가려지지 않는지는 눈으로'
def pictures(s):
    v=s.got('scenario_editor_pictures_made')
    if v:return ('ok' if v[-1][0]==v[-1][1] else 'bad'),f'그림 {v[-1][0]}장 가운데 {v[-1][1]}장을 만듦'
def tidied(s):
    v=s.got('scenario_editor_pictures_tidied')
    if v:return ('eye' if v[-1][0]==v[-1][1] else 'bad'),f'안 쓰는 얼굴 {v[-1][0]}장 가운데 {v[-1][1]}장을 옮김. 쓰는 얼굴이 남았는지는 눈으로'
def encircle(s):
    if s.got('encircle_broken') or s.got('encircle_ground_room'):return 'bad','포위점령 도우미가 멈췄거나 칠할 자리가 모자람'
    if s.got('encircle_ground',lambda v:v[0]&3):return 'eye','포위될 땅을 칠함'
def swallowed(s):
    if s.falls:return 'eye','; '.join(s.falls[:3])+' (세력을 흡수한 것이면 정상)'
    if s.on>=5:return 'eye',f'{s.on}순 동안 한 세력에 도시 3곳이 한꺼번에 넘어간 적 없음'
def both_original(s):
    a,b=corps_new(s),duel(s)
    if a and b:return ('bad',a[1]+'; '+b[1]) if 'bad' in (a[0],b[0]) else ('eye',a[1]+'; '+b[1])
# ---- 「시험 한판」 (edui1227-52, development/gamecheck/make_one_run.py): every officer of three forces has one of the tactics 256, 257, 258, 1255 and nothing else, 29 formations of the player's stand
# in their places, one for each shape, and an attack from the side costs 222 %, from behind 333 %: numbers that no table of the mod has
def new_tactics(s):
    v=s.got('tactic_roll',lambda v:v[0]==999);n=sum(x[2]&1 for x in v)
    if n:return 'ok',f'추가 번호의 새 전법을 {len(v)}번 판정해 {n}번 발동함'
    if s.on>=18:return 'bad',f'{s.on}순이 지나도 새 전법이 발동하지 않음 (판정 {len(v)}번)'
def tactic_scene(s):
    v=s.got('scenario_editor_letter_shown');f=s.got('scenario_editor_cut_face')
    if any(not x[1] for x in v):return 'bad','새 전법의 글씨가 회색 칸으로 나옴'
    if v or f:return 'eye',f"큰 연출이 나옴: 글씨 {len(v)}번, 부대장 얼굴 {len(f)}번 (전법 {', '.join(map(str,sorted({x[0] for x in f}))) or '없음'}). 이름은 눈으로"
def shapes(s):
    out={v[0] for v in s.got('scenario_editor_troop_shown')};lost=s.got('scenario_editor_ship_missing',lambda v:v[0]>=4)
    if lost:return 'bad',f'부대 모형 {len({v[0] for v in lost})}종을 읽지 못함'
    if s.got('scenario_editor_ship_archives',lambda v:v[1]!=3):return 'bad','부대 모형이 게임 자료 색인에 없음'
    if out:return 'eye',f'새 모형으로 나온 부대가 있음 (기록은 처음 12번까지, 모양 {len(out)}종). 모형이 모자란 때 {len(s.got("scenario_editor_ship_none_left"))}번'
def one_thread(s):   # edui1227-46: who chooses the look of a troop while troops are drawn (the first records of a game come from its loading and say nothing)
    apart=s.got('scenario_editor_look_apart');same=max((v[0] for v in s.got('scenario_editor_look_same')),default=0)
    if apart:return 'bad',f'그리는 스레드가 아닌 곳에서 부대 모형을 고른 때 {len(apart)}번(같은 스레드 {same}번 이상). 세션이 기록을 읽고 고칠 것'
    if same>=10:return 'ok',f'부대 모형을 고른 때 {same}번 이상이 모두 그리는 스레드'
# facing1228: what the editor's records say of the fronts (src/scenario_editor_facing.inl packs each into two numbers)
def front_said(v):return v[0]&511,v[0]>>9&7,v[0]>>12&63,v[0]>>18,v[1]&0xFFFF,v[1]>>16   # the troop, its front, how many it fights, how many stand around it, the cell it looks at, its own cell
def hurt_said(v):return v[0]&511,v[0]>>9&511,v[0]>>18,v[1]&0xFFFF,v[1]>>16   # the attacker, the one that is hit, the share, the damage before and after
def sides(s):
    n=Counter(hurt_said(v)[2] for v in s.got('scenario_editor_facing_hurt'))
    if n[222] or n[333]:return 'ok',f'시나리오에 적은 비율로 피해가 들어감: 옆 222% {n[222]}번, 뒤 333% {n[333]}번'
    if sum(n.values())>=60:return 'bad',f'옆·뒤 피해 {sum(n.values())}번이 모두 시나리오에 적은 비율이 아님'
def after_load(s):
    if s.kind!='편집 세이브':return
    t,p=s.got('scenario_editor_extra_tactics_back'),s.got('scenario_editor_extra_traits_back');lost=sum(v[1] for v in t+p)
    if lost:return 'bad',f'불러온 뒤 돌아오지 못한 새 전법·새 개성 {lost}칸'
    if t and p and any(v[2]&1 for v in s.got('tactic_roll',lambda v:v[0]==999)):return 'ok',f'불러온 뒤 새 전법 {t[-1][0]}칸과 새 개성 {p[-1][0]}칸이 돌아왔고, 새 전법이 다시 발동함'
# facing1228: cells around a cell, from north and clockwise, as facing_rules.h counts them
def cube(c):x=c%220;return x,c//220+x//2
def steps(a,b):(q,r),(x,y)=cube(a),cube(b);x-=q;y-=r;return max(abs(x),abs(y),abs(x-y))
ROUND=[(0,-1),(1,0),(1,1),(0,1),(-1,0),(-1,-1)]
def around(a,b,face):   # the number of cell b in the table of a troop on a that looks to face, None beyond three steps
    k=steps(a,b);(q,r),(x,y)=cube(a),cube(b)
    if not 1<=k<=3:return
    for i in range(6*k):
        m,j=divmod(i,k);u,v=ROUND[m],ROUND[(m+2)%6]
        if (q+u[0]*k+v[0]*j,r+u[1]*k+v[1]*j)==(x,y):return 3*k*(k-1)+(i-face*k)%(6*k)
ATTACKS={int(n):v['atk'] for n,v in json.loads((P/'development/facing_design_20261228.json').read_text('utf-8'))['d'].items()}
AHEAD=(0,6,18)   # place 1 of 「시험 한판」
def may(form,i):
    a=ATTACKS.get(form,'1'*36);reach=max(k for k in (1,2,3) if k==1 or '1' in a[3*k*(k-1):3*k*(k+1)])
    return a[i]=='1' or i>=3*reach*(reach+1) or form==1 and i in AHEAD
def look(s,row):   # the fronts said since the last reading, for the troops that stood still between the two
    was,s.troops,said,s.fronts=s.troops,row,s.fronts,[]
    for n,face,_,_,cell,stand in said:
        a,b=was.get(n),row.get(n)
        if not a or not b or a[0]!=b[0]:continue
        i=around(stand,cell,face);good=i is not None and may(b[1],i);s.looks[good]+=1;s.far+=good and i>=18
    for n,b in row.items():
        if b[1] in (8,9) and b[4] in (2,3):
            a=was.get(n);k=(n,b[0],b[4]);s.siege[k]=s.siege.get(k,0)+1 if a and a[0]==b[0] and a[3]==b[3] else 1;s.stood[b[4]]=max(s.stood.get(b[4],0),s.siege[k])
def fronts(s):
    if s.name!=ONE:return
    good,wrong=s.looks[True],s.looks[False]
    if wrong>=3 and wrong*10>good+wrong:return 'bad',f'진형표에 없는 칸을 본 때 {wrong}번(견준 {good+wrong}번). 세션이 기록을 읽고 판단할 것'
    part=sum(f[2]<f[3] for f in map(front_said,s.got('scenario_editor_facing_front')))
    if good>=10 and part:return 'ok',f'제자리에 선 부대가 고른 적 {good}번이 모두 진형표의 칸에 있음(어긋남 {wrong}번). 둘레의 적 일부만 공격한 때 {part}번'
def cells_shown(s):   # edui1227-56: the cells of the troop under the mouse; the colours themselves are for the eye
    if s.got('scenario_editor_facing_view_taken'):return 'bad','공격 칸을 칠할 색 번호를 게임이 이미 쓰고 있어 칠하지 못함'
    v=s.got('scenario_editor_facing_view');n=sum((x[0]>>13&63)>0 for x in v)
    if n:return 'eye',f'마우스를 올린 부대 {len({x[0]&511 for x in v})}개의 공격 칸을 {n}번 칠함. 색이 보이는지는 눈으로'
def walls(s):
    n=len(s.got('scenario_editor_facing_wall'))
    if n:return 'ok',f'원작 사거리 밖의 칸에서 성벽이나 시설을 때림 {n}번'   # formrules1228-19
    if s.stood.get(2,0)>=2:return 'ok','정란이나 충차가 목표 성의 성벽 바로 앞 칸에 서서 머묾'
    if s.stood.get(3,0)>=4:return 'eye','정란이나 충차가 성벽에서 두 칸 떨어져 20초 넘게 섬. 앞이 막혔는지는 눈으로'
def cells_kept(s):
    if s.kind!='편집 세이브' or s.name!=ONE:return
    n=sum(hurt_said(v)[2] in (222,333) for v in s.got('scenario_editor_facing_hurt'))
    if s.far and n:return 'ok',f'불러온 뒤 3칸 앞의 적을 고른 때 {s.far}번(시나리오에만 있는 칸), 222%·333% 피해 {n}번'
# edui1228: formations of the player's, and the front that only a scenario with values of its own has
def rules_set(ini=None):   # formrules1228: the player's own values of the 14 formations (「진형 규칙」) hold in the original scenarios too
    if ini is None:
        try:
            sys.path.insert(0,str(P/'tools'));import san14_paths
            raw=(Path(san14_paths.game_root())/'AI_TacticsMod/기능설정.ini').read_bytes();ini=raw.decode('utf-16' if raw[:2]==b'\xff\xfe' else 'utf-8-sig','replace')
        except OSError:return False
    m=re.search(r'^\[form_rules\]([^\[]*)',ini,re.M);return bool(m and re.search(r'^(?:stats|front|match)[ \t]*=[ \t]*\S',m[1],re.M))
def as_shipped(s):
    if s.kind!='원작' or s.on<1:return
    n=sum(len(s.got('scenario_editor_facing_'+k)) for k in ('front','hurt','view'))
    if n and rules_set():return
    if n:return 'bad',f'고치지 않은 시나리오에서 방향 기록 {n}개가 나옴. 원작과 같아야 함'
    return 'ok',f'고치지 않은 시나리오 {s.on}순 동안 방향 공격, 옆·뒤 피해, 칸 색이 하나도 없음'
def own_mark(s):
    made=s.got('scenario_editor_form_mark');lost=s.got('scenario_editor_form_mark_empty')+[v for v in made if not v[0]]
    if lost:return 'bad',f'진형 그림 {len(lost)}개를 화면에 내지 못함'
    if made:return 'eye',f'새 진형 그림 {len(made)}개가 화면에 나옴. 모양은 눈으로'
ONE='시험 한판'
ONE_GIVES={**{n:{0} for n in range(21,51)},51:{1},52:{1}}   # make_one_run.py: thirty formations for forces, the last two for a trait
def given_form(trait):   # 15-1, 15-2: giving is done in the editor, the proof is a value of the formation in a game (advisor 2026-12-28)
    def f(s):
        gives=ONE_GIVES if s.name==ONE else s.given;n={v[0]&255 for v in s.got('scenario_editor_form_value') if trait in gives.get(v[0]&255,())}
        if n:return 'eye',f"{'개성' if trait else '세력'}에 준 새 진형 {len(n)}개의 값이 게임에서 쓰임. 출진 창의 이름과 그림은 눈으로"
    return f
EU,I2,I1,GD,YD,JB,BB,OJ,DT,GG,GA='유럽 삼국지','임진왜란 확대2','임진왜란 확대','관도대전 확대','요동정벌 확대','적벽대전 확대','1차 북벌 확대','오장원 확대','반동탁 확대','고구려침공 확대','삼국가야 확대'
MAPS=(EU,I2,I1,GD,YD,JB,BB,OJ,DT,GG,GA);SEVEN=(GD,YD,JB,BB,OJ,DT,GG);ANY=None;ORIG='원작'
JUDGES={
 '12-1':(ANY,fronts),'12-4':(ANY,walls),'12-6':(ANY,cells_kept),'12-8':(ANY,cells_shown),   # number of the document: (the scenarios it is seen in, judge)
 '1-1':((EU,),corps_new),'1-2':((EU,),corps_edit),'1-3':((EU,),duel),'1-4':((EU,),saved),'1-5':((EU,),counts(2,2,2)),
 '2-1':((I2,),runs(10)),'2-3':((I2,),duel),'2-4':((I2,),backdrop),'2-9':((I2,),tribe_city),'2-13':((I2,),counts(8,3,2)),
 '2-15':((I2,),lambda s:('eye',f'{s.on}순 진행. 진군로와 뱃길 보급은 눈으로') if s.on>=36 else None),
 '2-16':((I2,),shown(16,17)),'2-17':((I2,),shown(15,18)),'2-19':((I2,),supply),
 '2-20':((I2,I1),event('ship_reach_three',lambda v:v[0]==15,'판옥선이 3칸 거리에서 싸움')),
 '2-23':((I2,JB),helm),'2-25':(ANY,errands),
 '3-1':((GD,),forces(1,'유벽','장연','진란')),'3-2':((GD,),runs(10)),'3-5':((GD,),empty('장자','신식','여음','발간')),'3-6':((GD,),counts(5,3,2,2)),
 '4-1':((YD,),forces(1,'막호발')),'4-4':((YD,),together(empty('임황','경주','송막','백단','소리부','오주'),counts(3,3,2))),
 '5-1':((JB,),then_eye(together(counts(5,3,2),forces(1,'유기')))),'5-2':((BB,),then_eye(together(counts(6,5),forces(1,'맹달')))),
 '5-3':((OJ,),then_eye(together(counts(7,3),forces(1,'신의','양추')))),'5-4':((DT,),then_eye(counts(4,2,2))),
 '5-5':((GG,),then_eye(counts(3,3,2))),'5-6':((GA,),then_eye(together(counts(3,3,2,2,2),forces(3,'적쇠')))),'5-7':((I1,),then_eye(counts(6,3,2))),
 '5-8':(MAPS,stalls),'5-10':(MAPS,swallowed),'5-11':(MAPS,corps_join),'5-12':(SEVEN,backdrop),
 '6-1':(MAPS,old_save),'6-2':((I2,I1),event('scenario_editor_ships_settled',words='옛 세이브의 배 번호를 원작 번호로 맞춤',answer='eye')),
 '6-3':(ANY,ramp_up),'6-4':(ANY,ramp_drop),'6-5':(ANY,ramp_load),'6-6':(ANY,ramp_time),'6-8':(ANY,reward),'6-9':(ANY,encircle),'6-10':(ORIG,both_original),
 '6-13':(ANY,built),'6-14':(ORIG,helm_far),'6-15':(('간웅 v1','간웅 v2'),runs(3)),
 '7-1':(ANY,event('scenario_editor_form_value',lambda v:21<=(v[0]&255)<=32,'새 진형의 값으로 싸움',answer='eye')),
 '7-6':(ANY,cut),'7-7':(ANY,event('scenario_editor_cut_face',words='새 전법이 부대장 얼굴로 크게 나옴',answer='eye')),
 '7-8':(ANY,event('scenario_editor_picture_made',lambda v:v[1],'편집기에서 그림을 만듦',answer='eye',wrong=lambda s:s.got('scenario_editor_paste_failed') and '그림을 읽는 일이 중간에 멈춤')),
 '7-10':(ANY,pictures),'7-11':(ANY,tidied),'6-16':(ANY,event('ambush_load_late',words='게임 도중 켠 매복이 세이브의 기록을 읽음',answer='eye')),
 '15-1':(ANY,given_form(1)),'15-2':(ANY,given_form(0)),
 '15-3':(ANY,own_mark),'15-6':(ORIG,as_shipped),
 '14-1':((ONE,),new_tactics),'14-2':((ONE,),tactic_scene),'14-3':((ONE,),shapes),'14-4':((ONE,),one_thread),'14-5':((ONE,),sides),'14-6':((ONE,),after_load),'14-7':((ONE,),runs(6)),
 '6-17':(('조위의 비장','제갈량의 모험'),lambda s:('eye',f'{s.on}순 진행. 관직과 태수는 눈으로') if s.on>=1 else None)}
EVENTS=sorted({n for n in re.findall(r"""(?:got|event)\(['"]([a-z_0-9]+)['"]""",Path(__file__).read_text('utf-8'))}|{'load_host_phase','scenario_editor_new_game_applied','scenario_editor_save_applied','scenario_editor_session','perf_spike'})
TRIPS=('retake_departed','retake_guard_departed','retake_done_return')
COMBAT=('helm_launch','helm_target','helm_no_target','helm_departed','helm_ring_departed','departure_garrison','helm_failed','retake_no_work','tactic_roll')+TRIPS   # these come out of SAN14_CombatAI.log
# ---- the document
def document(path=None):   # [(heading, {number: (what to do, what is right)})]
    out=[];head=None
    for l in (path or DOC).read_text('utf-8').splitlines():
        if l.startswith(('## ','### ')):out.append((l.lstrip('# '),{}))
        if l.startswith('| 번호'):head=[x.strip() for x in l.strip('|').split('|')]
        m=re.match(r'\| (\d+-\d+)([^|]*)\|',l)
        if m and head:
            c=[x.strip() for x in l.strip().strip('|').split('|')];d=dict(zip(head,c));what=d.get('할 일') or d.get('전장') or d.get('볼 것','');right=d.get('맞으면 이렇게 됩니다') or d.get('볼 것','')
            out[-1][1][m[1]]=(re.sub(r'\*\*','',what),right,'★' in m[2])
    return [x for x in out if x[1]]
def load():return json.loads(KEPT.read_text('utf-8')) if KEPT.exists() else {}
def save(kept):KEPT.parent.mkdir(exist_ok=True);t=KEPT.with_suffix('.tmp');t.write_text(json.dumps(kept,ensure_ascii=False,indent=1),'utf-8');t.replace(KEPT)
def merge(kept,new,version,day):
    """What a run says over what is kept: the user's word stands till the user changes it; a bad is not covered by a later eye."""
    changed=[]
    for n,(a,w) in new.items():
        old=kept.get(n)
        if old and old['by']=='사용자' and a!='bad':continue
        if old and old['by']=='도구' and a=='eye':continue
        if old and old['by']=='감시기' and (old['answer']==a and old['words']==w or old['answer']=='ok' and a=='eye' or old['answer']=='bad' and a=='eye' and old['version']==version):continue
        if old and old['by']=='사용자' and old.get('against')==w:continue
        kept[n]={'answer':a,'words':w,'by':'감시기','version':version,'day':day}
        if old and old['by']=='사용자':kept[n]['words']+=f" (사용자는 {WORD[old['answer']]}으로 답함)"
        changed.append(n)
    return changed
def fill(kept,path=None):   # the column 결과, the last of its row
    path=path or DOC;raw=path.read_bytes().decode('utf-8');end='\r\n' if '\r\n' in raw else '\n';out=[]
    for l in raw.split(end):
        m=re.match(r'\| (\d+-\d+)[^|]*\|',l)
        if m and m[1] in kept and l.rstrip().endswith('|'):
            k=kept[m[1]];cell=f"{WORD[k['answer']]} · {k['words']} ({k['by']}, {k['version']}, {k['day']})".replace('|','/');l=l.rstrip()[:-1].rpartition('|')[0]+f'| {cell} |'
        out.append(l)
    new=end.join(out)
    if new!=raw:path.write_bytes(new.encode('utf-8'))
def installed():   # (version, warnings)
    sys.path.insert(0,str(P/'tools'));import san14_paths
    root=Path(san14_paths.game_root())/'AI_TacticsMod';m=re.search(r'v[\d_.]+-local\d+',(root/'backup/input_state.json').read_text('utf-8',errors='replace'));warn=[]
    raw=(root/'기능설정.ini').read_bytes();ini=raw.decode('utf-16' if raw[:2]==b'\xff\xfe' else 'utf-8-sig','replace')
    for key,good,why in (('ai_trace_original','0','모드가 꺼진 채 원작만 도는 진단 상태입니다'),('ai_trace_capture','0','무거운 기록이 켜져 있습니다'),('adjacency_ramp','1','판 6의 6-3~6-6을 볼 수 없습니다'),('group_board','1','여러 부대 이동을 볼 수 없습니다')):
        v=re.search(rf'^\s*{key}\s*=\s*(\S+)',ini,re.M)
        if v and v[1]!=good:warn.append(f'{key}={v[1]}: {why}')
    return m[0] if m else '판 모름',warn
class Board:
    def __init__(self,version='',keep=True):self.version,self.keep=version,keep;self.kept=load() if keep else {};self.seg=None;self.all=[];self.day=time.strftime('%m-%d');self.told={};self.broken={};self.busy=False;self.given={}   # given: formation -> {0 a force, 1 a trait}, of the whole run
    def world(self,kind,at):
        if self.seg and kind!='원작' and self.seg.kind=='원작' and not self.seg.first:self.seg.kind=kind;return   # the word on the world that has just begun
        s=Segment(kind,at);s.given=self.given;s.before=(self.seg.before+self.seg.days)[-800:] if self.seg else [];self.seg=s;self.all.append(s)
    def event(self,t,name,v):
        if name=='load_host_phase':
            if v[0]==1:self.world('원작',t)
        elif name=='scenario_editor_new_game_applied':self.world('편집 시나리오',t)
        elif name=='scenario_editor_save_applied':self.world('편집 세이브',t)
        elif name=='scenario_editor_session':self.world('편집 중',t)
        elif name=='perf_spike' and self.seg and self.seg.first:(self.seg.choked if self.busy and v[0]>=1000 else self.seg.stalls).append(v[0])
        elif name=='scenario_editor_form_give':self.given.setdefault(v[0]&255,set()).add(v[0]>>16&1)
        if name in TRIPS and self.seg:self.seg.trip(name,v,v.day)
        if name=='scenario_editor_facing_front' and self.seg:self.seg.fronts.append(front_said(v))
        if name in EVENTS:
            if not self.seg:self.world('시작 전',t)
            h=self.seg.hits.setdefault(name,[]);h.append(v)
            if len(h)>20000:del h[:10000]
    def row(self,r):
        self.busy=r.get('pc',0)>=95 and sum(c for _,c in r.get('others',()))>=400   # a build of ours took the machine: 7.4 seconds on 2026-12-27
        s=self.seg
        if not s:return
        s.hung=max(s.hung,(getattr(s,'hangs',0)+1) if r.get('hung') else 0);s.hangs=(getattr(s,'hangs',0)+1) if r.get('hung') else 0
        if r.get('state') and s.kind!='편집 중':s.take(r['state'])
        if r.get('troops') is not None:look(s,{int(n):x for n,x in r['troops'].items()})
        if r.get('ships') is not None:
            at=[x[1] for x in r['ships'].values() if x[2]]
            if any(n not in (17,18,20) for n in at):s.supply=-1
            elif at and not s.supply and r.get('afloat',{}).get('20',r.get('afloat',{}).get(20,[0,0,0]))[1]:s.supply=1
    def replay(self,events,rows):   # a recording of before, line by line
        i=0
        for r in rows:
            while i<len(events) and events[i][0]<=r['t']:self.event(*events[i]);i+=1
            self.row(r)
        for e in events[i:]:self.event(*e)
    def judge(self,segments=None):
        new={}
        for s in segments or self.all[-1:]:
            for n,(where,f) in JUDGES.items():
                if s.first is None and n not in ('7-6','7-7','7-8','7-10','7-11'):continue
                if where==ORIG and s.kind!='원작' or isinstance(where,tuple) and s.name not in where:continue
                try:a=f(s)
                except Exception as x:   # one judge that is wrong must not end the recording (2-9, 2026-12-27)
                    if n not in self.broken:self.broken[n]=repr(x);print(f'[{n}] 판정 코드가 틀림: {x!r}',flush=True)
                    continue
                if a and not (n in new and (new[n][0]=='bad' or new[n][0]=='ok' and a[0]=='eye')):new[n]=a
        return new
    def judge_all(self):merge(self.kept,self.judge(self.all),self.version,self.day);self.keep and save(self.kept)
    def tick(self):   # every few seconds: what is new, kept and shown
        new=merge(self.kept,self.judge(),self.version,self.day)
        if self.keep:
            if new:save(self.kept)
            PAGE.write_text(self.page(),'utf-8')
        said=[]
        for n in new:
            a=self.kept[n]
            if self.told.get(n)!=a['answer']:self.told[n]=a['answer'];said.append(f"[{n}] {WORD[a['answer']]}: {a['words']}")
        return said
    def close(self,code):
        if code not in (None,0,259) and self.seg:self.seg.crash=True
        merge(self.kept,self.judge(self.all),self.version,self.day)
        if self.keep:save(self.kept);fill(self.kept);PAGE.write_text(self.page(),'utf-8')
        s=self.seg;return f"게임이 비정상으로 끝남({code:#x}): {s.name or s.kind} {'/'.join(map(str,s.last['date'])) if s.last else ''}" if s and s.crash else ''
    def page(self):
        e=html.escape;s=self.seg;now=s.name if s else '';doc=document() if DOC.exists() else [];here=[n for n,(w,_) in JUDGES.items() if now and isinstance(w,tuple) and now in w or w==ORIG and s and s.kind=='원작' and s.first]
        plays={p for p,items in doc if any(n in here for n in items) and not p.startswith(('모든','판 6','판 7'))}
        def row(n,x):
            k=self.kept.get(n);a=k['answer'] if k else 'none';return f"<tr class={a}><td>{n}{'★' if x[2] else ''}<td>{e(x[0])}<td>{e(x[1])}<td><b>{WORD.get(a,'아직')}</b> {e(k['words']) if k else ''}"
        table=lambda items:'<table>'+''.join(row(n,x) for n,x in items)+'</table>'
        out=['<!doctype html><meta charset=utf-8><meta http-equiv=refresh content=5><title>게임 확인</title><style>body{font:16px/1.5 "Malgun Gothic",sans-serif;margin:24px auto;max-width:1200px;background:#fafafa;color:#222}table{border-collapse:collapse;width:100%}td{border-bottom:1px solid #ddd;padding:6px 8px;vertical-align:top}td:first-child{white-space:nowrap;font-weight:bold}td:last-child{width:32%}.ok b,.tool b{color:#137333}.bad{background:#fde8e6}.bad b{color:#b3261e}.eye{background:#fff8e1}.eye b{color:#8a5a00}.none b{color:#777;font-weight:normal}</style>',
            f"<h1>{e(now or '게임을 기다립니다')}</h1><p>{e(self.version)} · {e(s.kind) if s else ''} · {'시작한 뒤 '+str(s.on)+'순' if s and s.first else ''} · {time.strftime('%H:%M:%S')}</p>"]
        total=[n for _,i in doc for n in i];c=Counter(self.kept[n]['answer'] for n in total if n in self.kept);out.append(f"<p>전체 {len(total)}개: 됨 {c['ok']} · 도구로 확인 {c['tool']} · 눈으로 확인 {c['eye']} · 이상 {c['bad']} · 아직 {len(total)-sum(c.values())}</p>")
        for p,items in doc:
            if p in plays:out.append(f'<h2>지금 이 판에서 할 일: {e(p)}</h2>'+table(items.items()))
        for p,items in doc:
            if p not in plays:left=[(n,x) for n,x in items.items() if self.kept.get(n,{}).get('answer') not in ('ok','tool')];out.append(f'<details><summary>{e(p)} (남은 것 {len(left)})</summary>{table(items.items())}</details>')
        return '\n'.join(out)
def main():
    p=argparse.ArgumentParser(description=__doc__.split('\n')[0]);p.add_argument('--show',action='store_true');p.add_argument('--mark',nargs='+');p.add_argument('--tool',nargs='+');o=p.parse_args();kept=load();known={n for _,i in document() for n in i}
    if o.mark:
        n,a,*w=o.mark
        if n not in known or a not in ('ok','bad','clear'):p.error('번호 ok|bad|clear 말')
        if a=='clear':kept.pop(n,None)
        else:kept[n]={'answer':a,'words':' '.join(w) or '화면으로 확인','by':'사용자','version':installed()[0],'day':time.strftime('%m-%d')}|({'against':kept[n]['words']} if kept.get(n,{}).get('answer')=='bad' else {})
        save(kept);fill(kept)
    if o.tool:   # never over what was seen in the game, but for an old 'look at it' of the watcher
        n,*w=o.tool
        if n not in known or not w:p.error('번호 말')
        old=kept.get(n)
        if old and (old['by']=='사용자' or old['answer']=='ok'):print(n,'은 이미 게임에서 답이 있음:',old['words'])
        else:kept[n]={'answer':'tool','words':' '.join(w),'by':'도구','version':installed()[0],'day':time.strftime('%m-%d')};save(kept);fill(kept)
        return
    for head,items in document():
        print(head)
        for n,x in items.items():k=kept.get(n);print(f"  {n:5} {WORD[k['answer']]+': '+k['words'] if k else '아직'}")
if __name__=='__main__':main()
