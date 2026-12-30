"""tools/game_check.py without the game: the readers on two worlds of the restored engine, the judges on made runs, and the runs kept on this PC (argument: a game_watch folder).
What this PC does not have (the worlds, the user's document) is said to be skipped."""
import copy,json,os,sys,tempfile
from pathlib import Path
P=Path(__file__).resolve().parents[1];sys.path.insert(0,str(P/'tools'))
import game_check as gc,watch_game as wg
ran=[];skipped=[]
def check(ok,what):
    ran.append(what)
    if not ok:raise SystemExit('FAIL '+what)
# every name a judge asks for comes through the filter of the recorder
for n in gc.EVENTS:check(wg.heard(f"2026-12-27 day=1 thread=1 {n} army={999 if n=='tactic_roll' else 0} value=1 hex=1",n in gc.COMBAT),'heard '+n)
check(not wg.heard('2026-12-27 day=1 thread=1 tactic_roll army=99 value=1 hex=1',True),'the tactics of the original are not kept')
if gc.DOC.exists():
    have={n for _,i in gc.document() for n in i};check(set(gc.JUDGES)<=have,'every judged number is in the document '+str(set(gc.JUDGES)-have))
    with tempfile.TemporaryDirectory() as d:
        t=Path(d)/'a.md';t.write_bytes(gc.DOC.read_bytes());gc.fill({'1-3':{'answer':'ok','words':'평|지','by':'사용자','version':'v','day':'d'}},t);a,b=gc.DOC.read_bytes().decode().splitlines(),t.read_bytes().decode().splitlines()
        off=[(x,y) for x,y in zip(a,b) if x!=y];check(len(a)==len(b) and len(off)==1 and off[0][1].startswith('| 1-3 ') and off[0][1].count('|')==off[0][0].count('|'),'one cell is filled')
else:skipped.append('document')
def world(name):
    import original_bench as ob
    w=ob.World(name);return w
try:w57,w05=world('57'),world('s05')
except OSError:skipped.append('worlds');w57=None
if w57:
    s=gc.state(w57,w57.root);check(s['forces']['1']=='조조' and s['forces']['11']=='유장' and gc.many(s)==[6],'world 57: rulers and corps');check(s['cities']['15']==['진류',3] and gc.owner(s,s['cities']['15'])==1 and gc.owner(s,s['cities']['21'])==0,'world 57: owners');print(s['name'],s['date'],s['me'])
    s=gc.state(w05,w05.root);check(gc.many(s)==[6,2],'world s05: corps');print(s['name'],s['date'],s['me'])
# made runs
def st(name,day,corps,forces=None,cities=None,me=1):
    forces=forces or {str(i+1):f'왕{i+1}' for i in range(len(corps))};c={};k=0
    for f,n in enumerate(corps,1):
        for o in range(1,n+1):k+=1;c[str(k)]=[f,o,k]
    return {'name':name,'date':[200,1+day//30,day%30+1],'me':me,'forces':forces,'corps':c,'cities':cities or {'1':['가',1],'2':['나',2],'3':['다',0]}}
def play(steps,code=0):
    b=gc.Board('test',keep=False)
    for x in steps:
        if isinstance(x,tuple):b.event('10:00:00',*x)
        else:
            for _ in range(2):b.row({'state':x})
    said=b.close(code);return {n:v['answer'] for n,v in b.kept.items()},b,said
new=[('load_host_phase',[1,0,0]),('scenario_editor_new_game_applied',[1,1,0])]
r,_,_=play(new+[st('관도대전 확대',0,(5,3,2,2,1),{'1':'조조','2':'원소','3':'손책','4':'유표','5':'유벽'})]);check(r.get('3-6')=='ok' and '3-1' not in r and '3-2' not in r,'the first day: corps only')
F={'1':'조조','2':'원소','3':'손책','4':'유표','5':'유벽','6':'장연','7':'진란'}
r,_,_=play(new+[st('관도대전 확대',d,(5,3,2,2,1,1,1),F) for d in range(0,110,10)]);check(r.get('3-1')=='ok' and r.get('3-2')=='ok','ten 순')
r,_,_=play(new+[st('관도대전 확대',d,(4,3,2,2,1),dict(list(F.items())[:5])) for d in (0,10)]);check(r.get('3-1')=='bad' and r.get('3-6')=='bad','missing forces and corps')
r,_,said=play(new+[st('관도대전 확대',0,(5,3,2,2),F)],0xC0000005);check(r.get('3-2')=='bad' and '관도대전' in said,'a crash')
r,_,_=play(new+[st('유럽 삼국지',0,(2,2,2)),st('유럽 삼국지',0,(3,2,2))]);check(r.get('1-1')=='ok' and r.get('1-5')=='ok','a new corps')
r,_,_=play(new+[st('유럽 삼국지',0,(2,2,2)),st('유럽 삼국지',0,(3,2,2))],0xC0000005);check(r.get('1-1')=='bad','a new corps, then a crash')
a=st('유럽 삼국지',0,(2,2,2));b=copy.deepcopy(a);b['cities']['1'][1]=2;r,_,_=play(new+[a,b]);check(r.get('1-2')=='ok','a city to another corps')
load=[('load_host_phase',[1,0,0]),('scenario_editor_save_applied',[1,0,0])]
r,_,_=play(new+[a,b]+load+[b]);check(r.get('1-4')=='ok','saved and loaded')
r,_,_=play(new+[a]+load+[b]);check(r.get('1-4')=='eye','loaded something else')
r,_,_=play(new+[a]+load+[st('유럽 삼국지',50,(2,2,2))]);check('1-4' not in r,'a save of another day is not judged')
r,_,_=play(new+[a,('scenario_editor_duel_ground',[220*50+60,1,0])]);check('1-3' not in r,'a ground without a duel is not a duel seen')
r,_,_=play(new+[a,('scenario_editor_duel_ground',[220*50+60,1,0]),('duel_manual_begin',[1,1,1])]);check(r.get('1-3')=='eye','a duel')
r,b_,_=play(new+[a]);check(set(r)=={'1-5'},'nothing done: nothing said '+str(r))
r,_,_=play(new+[st('간웅 v1',d,(1,1)) for d in (0,10,20,30)]);check(r.get('6-15')=='ok','간웅 goes on')
r,_,_=play(new+[a]+[('adjacency_ramp_army',[5,40,x]) for x in (4,8,12)]);check(r.get('6-3')=='ok','the charge goes up')
r,b2,_=play(new+[st('임진왜란 확대2',d,(8,3,2,1),{'1':'가','2':'나','3':'다','46':'의병'},{'47':['상주',46]}) for d in (0,100)]);b2.seg.last['corps']['46']=[46,1,1];check(gc.tribe_city(b2.seg)[0]=='ok','the city of the 의병')
def one(*lines,kind=new,days=(0,10)):   # 「시험 한판」: lines as the log has them
    ev=[wg.parse(f'10:00:00 2026-12-28 10:00:00 day=81750 thread={t} {n} army={a} value={v} hex={h}')[1:] for t,n,a,v,h in lines]
    return play(kind+[st('시험 한판',d,(1,1,1)) for d in days]+ev)[0]
r=one();check(not r,'시험 한판, nothing seen yet '+str(r))
r=one((5,'tactic_roll',999,400,26),(5,'tactic_roll',999,400,27));check(r=={'14-1':'ok'},'a new tactic is used '+str(r))
r=one((5,'tactic_roll',999,400,26),days=range(0,190,10));check(r.get('14-1')=='bad' and r.get('14-7')=='ok','eighteen 순 and none came through')
r=one((5,'scenario_editor_troop_shown',7,1,0),(6,'scenario_editor_ship_taken',10,3,0));check(r.get('14-3')=='eye' and '14-4' not in r,'the records of the loading say nothing of the threads')
r=one((5,'scenario_editor_look_same',10,0,0));check(r.get('14-4')=='ok','the drawing thread chooses');r=one((5,'scenario_editor_look_same',100,0,0),(6,'scenario_editor_look_apart',6,5,0));check(r.get('14-4')=='bad','another thread chooses')
hurt=lambda share:(5,'scenario_editor_facing_hurt',1|2<<9|share<<18,100|share<<16,0)
r=one(hurt(333));check(r.get('14-5')=='ok','the share of the scenario');r=one(*[hurt(120)]*60);check(r.get('14-5')=='bad','the shares of the table')
r=one((5,'scenario_editor_letter_shown',1,1,0),(5,'scenario_editor_cut_face',256,40,0));check(r.get('14-2')=='eye','a big scene');r=one((5,'scenario_editor_letter_shown',1,0,0));check(r.get('14-2')=='bad','a grey box')
back=((5,'scenario_editor_extra_tactics_back',314,0,0),(5,'scenario_editor_extra_traits_back',2,0,0))
r=one(*back,kind=load);check('14-6' not in r,'loaded, not used yet');r=one(*back,(5,'tactic_roll',999,1,1),kind=load);check(r.get('14-6')=='ok','loaded and used');r=one((5,'scenario_editor_extra_tactics_back',313,1,0),kind=load);check(r.get('14-6')=='bad','one is lost')
r=one(*back,(5,'tactic_roll',999,1,1));check('14-6' not in r,'a new game is no load')
b_=play(new+[st('시험 한판',0,(1,1,1)),wg.parse('10:00:00 2026-12-28 10:00:00 day=81750 thread=5 scenario_editor_troop_shown army=7 value=1 hex=0')[1:],wg.parse('10:00:00 2026-12-28 10:00:00 day=81750 thread=5 scenario_editor_ship_none_left army=10 value=0 hex=0')[1:]])[1]
check('모자란 때 1번' in b_.kept['14-3']['words'],'a model that ran out is counted '+b_.kept['14-3']['words'])
real=[load[0]]+[wg.parse(f'10:00:00 2026-12-28 10:00:00 day=81750 thread=5 {n} army={a} value={v} hex={h}')[1:] for _,n,a,v,h in back]+[load[1],st('시험 한판',0,(1,1,1)),('tactic_roll',[999,1,1])]
check(play(new+[st('시험 한판',0,(1,1,1))]+real)[0].get('14-6')=='ok','the order of the game: what came back is said before the save is applied')
# facing1228: the cells of the table, a look that is not in it, siege engines, a save
c0=100*220+100;ahead3=c0-3*220;check([gc.around(c0,c0-220*k,0) for k in (1,2,3)]==[0,6,18] and gc.steps(c0,ahead3)==3 and gc.around(c0,c0+220,3)==0 and gc.around(c0,c0-220,3)==3,'cells around')
def gave(*lines,name='내 시나리오'):   # the editor first, a world it opened, then the game
    ev=[wg.parse(f'10:00:00 2026-12-28 10:00:00 day=81750 thread={t} {n} army={a} value={v} hex={h}')[1:] for t,n,a,v,h in lines]
    cut_=[k for k,e in enumerate(ev) if e[0]=='scenario_editor_form_give'];k=cut_[-1]+1 if cut_ else 0
    edit=[wg.parse('10:00:00 2026-12-28 10:00:00 day=81750 thread=5 scenario_editor_session army=1 value=1 hex=0')[1:]]
    return play((edit+ev[:k] if k else [])+new+[st(name,d,(1,1,1)) for d in (0,10)]+ev[k:])[0]
trait,force=(5,'scenario_editor_form_give',21|3<<8|1<<16,77,0),(5,'scenario_editor_form_give',21|3<<8,7,0);used=(5,'scenario_editor_form_value',21|3<<8,60,0)
r=gave(trait);check('15-1' not in r and '15-2' not in r,'given in the editor, not used in a game yet '+str(r))
r=gave(trait,used);check(r.get('15-1')=='eye' and '15-2' not in r,'a formation for a trait, used');r=gave(force,used);check(r.get('15-2')=='eye' and '15-1' not in r,'and for a force')
r=gave(trait,force,used);check(r.get('15-1')==r.get('15-2')=='eye','both');r=gave(trait,(5,'scenario_editor_form_value',22|3<<8,60,0));check('15-1' not in r and '15-2' not in r,'another formation says nothing of this one')
r=one((5,'scenario_editor_form_value',51|1<<8,60,0));check(r.get('15-1')=='eye' and '15-2' not in r,'시험 한판: the trait gives 51');r=one((5,'scenario_editor_form_value',21|1<<8,60,0));check(r.get('15-2')=='eye' and '15-1' not in r,'and a force 21')
r=one((5,'scenario_editor_form_mark',1,21,0));check(r.get('15-3')=='eye' and '15-6' not in r,'its picture');r=one((5,'scenario_editor_form_mark',0,21,0));check(r.get('15-3')=='bad','no picture')
shipped=[x for x in new if x[0]=='load_host_phase'] if isinstance(new[0],tuple) else new[:1]
def plain(*lines):return play(shipped+[st('반동탁연합',d,(1,1,1)) for d in (0,10,20)]+[wg.parse(f'10:00:00 2026-12-28 10:00:00 day=81750 thread=5 {n} army={a} value={v} hex=0')[1:] for n,a,v in lines])[0]
gc_rules=gc.rules_set;gc.rules_set=lambda:False
check(plain().get('15-6')=='ok','an untouched game has no fronts '+str(plain()));check(plain(('scenario_editor_facing_view',7|3<<13,22100)).get('15-6')=='bad','colours in an untouched game')
gc.rules_set=lambda:True;check('15-6' not in plain(('scenario_editor_facing_view',7|3<<13,22100)),'the player has rules of his own: nothing to say');gc.rules_set=gc_rules
for text,want in (('[form_rules]\r\nstats=\r\nfront=1.2=1;\r\nmatch=\r\n\r\n[x]\r\n',True),('[form_rules]\r\nstats=\r\nfront=\r\nmatch=\r\n\r\n[x]\r\nfront=1\r\n',False),('[x]\r\nfront=1\r\n',False)):check(gc.rules_set(text)==want,'form rules in the settings '+repr(text))
def faced(cell,form=1,kind=new,n=12,dist=None,at=c0):   # troop 7 on at looks north at cell and fights one of three
    t={'troops':{'7':[189,form,0,c0,dist]}};b=gc.Board('test',keep=False)
    for x in kind:b.event('10:00:00',*x)
    for _ in range(2):b.row({'state':st('시험 한판',0,(1,1,1))})
    b.row(t)
    for _ in range(n):b.event('10:00:00','scenario_editor_facing_front',[7|1<<12|3<<18,cell|at<<16,0])
    b.event('10:00:00',*hurt(222)[1:2],list(hurt(222)[2:]))
    for _ in range(3):b.row(t)
    b.close(0);return {k:v['answer'] for k,v in b.kept.items()}
r=faced(ahead3);check(r.get('12-1')=='ok' and '12-6' not in r and '12-4' not in r,'three cells ahead '+str(r))
check(faced(c0+220).get('12-1')=='bad','the cell behind');check(faced(ahead3,3).get('12-1')=='ok','beyond the table of a formation')
check(faced(c0+220,3).get('12-1')=='bad','안행 does not attack behind');check(faced(ahead3,1,load).get('12-6')=='ok','the cells after a load')
check(faced(ahead3,8,dist=2).get('12-4')=='ok' and faced(ahead3,8,dist=3).get('12-4')=='eye','siege engines at the wall')
r=one((5,'scenario_editor_facing_view',7|3<<13|2<<19|1<<25,22100,0));check(r.get('12-8')=='eye','cells are painted');r=one((5,'scenario_editor_facing_view_taken',125,3,0));check(r.get('12-8')=='bad','no colour left')
check(faced(c0-220,at=c0-440).get('12-1')=='bad' and faced(c0-440,at=c0+220).get('12-1')=='ok','the cell it stood on is said by the record, not the one of the reading')
def trips(home):   # 25 troops leave on day 100; the first `home` of them come back the same day, the rest two days later
    v=lambda n,w,d:wg.parse(f'10:00:00 2026-12-27 10:00:00 day={d} thread=1 {n} army={w[0]} value={w[1]} hex=5')[1:]
    return [v('retake_guard_departed',(7,a),100) for a in range(25)]+[v('retake_done_return',(a,0),100 if a<home else 102) for a in range(25)]
r,_,_=play(new+[a]+trips(24));check(r.get('2-25')=='bad','troops that go home on the day they left')
r,_,_=play(new+[a]+trips(1));check(r.get('2-25')=='ok','troops that stay out');r,_,_=play(new+[a]+trips(0)[:10]);check('2-25' not in r,'too few to say')
r,_,_=play(new+[a]+trips(0)[:10]+[('retake_no_work',[7,3,900])]*60);check(r.get('2-25')=='eye','a rest that keeps them all in is told')
old=[('load_host_phase',[1,0,0]),st('적벽대전',0,(3,2))]
r,_,_=play(old+[('helm_failed',[301,28|3<<8|3<<16,34447])]*3);check(r.get('6-14')=='bad','시상 finds no way');r,_,_=play(old+[('helm_departed',[301,5|28<<16,900])]);check(r.get('6-14')=='eye','시상 sails')
r,_,_=play(old+[('departure_garrison',[26|2<<16,13526,4526])]);check(r.get('6-14')=='bad','a ship leaves too few at home');r,_,_=play(old+[('helm_ring_departed',[210,58|28<<16,31603]),('departure_garrison',[26|2<<16,13526,9526]),('departure_garrison',[26|3<<16,6722,4722])]);check(r.get('6-14')=='eye','six thousand stay; a retake unit is another matter')
ship=[('scenario_editor_ship_shown',[17,0,0])];sites=lambda n:[('scenario_editor_ships_install',[10|n<<8|7<<16|1<<24,1,0])]
i2=st('임진왜란 확대2',0,(8,3,2));r,_,_=play(new+[i2]+sites(21)+ship);check(r.get('2-16')=='bad','37 places of the pictures were refused');r,_,_=play(new+[i2]+sites(gc.hook_totals()[1])+ship);check(r.get('2-16')=='eye','all places')
kept={'1-3':{'answer':'ok','words':'x','by':'사용자','version':'v','day':'d'}};gc.merge(kept,{'1-3':('eye','y')},'v','d');check(kept['1-3']['by']=='사용자','the word of the user stands')
gc.merge(kept,{'1-3':('bad','z')},'v','d');check(kept['1-3']['answer']=='bad','but a bad is told')
b_.world('편집 시나리오','1');b_.row({'state':a});b_.row({'state':a});page=b_.page();check('유럽' in page and (not gc.DOC.exists() or '지금 이 판에서 할 일' in page),'the page')
for folder in sys.argv[1:]:   # a run of before: no state in its rows, so a made one with the day of the row; nothing may be called wrong that was right
    b=gc.Board('old',keep=False);ev=list(wg.events(Path(folder)));rows=[json.loads(x) for x in (Path(folder)/'watch.jsonl').read_text('utf-8').splitlines()];i=0
    for r in rows:
        while i<len(ev) and ev[i][0]<=r['t']:b.event(*ev[i]);i+=1
        d=r.get('day');b.row(dict(r,state={**st('임진왜란 확대2',0,(8,3,2)),'date':[d//360,d%360//30+1,d%30+1]}) if d else r)
    b.close(0);print(folder[-11:],{n:(v['answer'],v['words']) for n,v in b.kept.items()},len(b.all),'worlds')
# 2026-12-27: a build of ours held the whole machine and the picture stood still for 7.4 seconds: nothing of the map's
b=gc.Board('v',keep=False);b.world('편집 시나리오','1');b.seg.first=b.seg.last=st('관도대전 확대',0,(2,));b.seg.last=st('관도대전 확대',20,(2,))
b.row({'t':'2','pc':100,'others':[['cl.exe',1100]]});b.event('3','perf_spike',[7431,414]);check(gc.stalls(b.seg)[0]=='eye' and '세지 않음' in gc.stalls(b.seg)[1],'a stall while a build holds the machine is not of the map')
b.row({'t':'4','pc':40,'others':[['cl.exe',20]]});b.event('5','perf_spike',[1500,1]);check(gc.stalls(b.seg)[0]=='bad','a stall on a quiet machine is')
k={'5-1':{'answer':'tool','words':'파일','by':'도구','version':'v','day':'1'}};check(not gc.merge(k,{'5-1':('eye','열림')},'v','2') and k['5-1']['answer']=='tool','an eye does not cover what a tool found')
check(gc.merge(k,{'5-1':('bad','다름')},'v','2')==['5-1'] and k['5-1']['answer']=='bad','what the game shows does')
if w57:
    import subprocess,time
    here=Path(tempfile.mkdtemp());doc=here/'doc.md'
    if gc.DOC.exists():doc.write_bytes(gc.DOC.read_bytes())
    else:doc.write_text('','utf-8')
    gc.DOC,gc.PAGE,gc.KEPT=doc,here/'now.html',here/'kept/checks.json';wg.P=here
    one=subprocess.Popen([sys.executable,'-c','import time;time.sleep(16)']);s57=gc.state(w57,w57.root)
    class Fake(wg.Game):
        def terrain(self):return 1,bytes(wg.HEX_COUNT)
        def tree_map(self):return None
        def provinces(self,w):return None
        def scenery(self,w):return None
        def officers(self,w):return None
        def ships(self,w,t):return {},{}
    wg.find=lambda:one.pid;wg.image=lambda pid:1;wg.Game=Fake;gc.state=lambda g,w:s57
    check(wg.watch(time.monotonic()+60),'the recorder runs to the end');out=next((here/'build/development/game_watch').iterdir());rows=[json.loads(x) for x in (out/'watch.jsonl').read_text('utf-8').splitlines()]
    check(any(r.get('state') for r in rows) and (out/'verdict.txt').exists() and gc.PAGE.exists(),'its rows, its verdict and the page')
print(f'game_check_test passed: {len(ran)} checks'+(', skipped '+', '.join(skipped) if skipped else ''))
