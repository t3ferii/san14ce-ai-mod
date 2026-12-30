"""원작·승리이 시나리오의 시작 값 분포(map1224-77): 세력이 가진 성 수마다 성 하나의 병사·금·군량·무장 수.

  uv run --no-project python -I -X utf8 tools/map_mock/start_values.py

읽기만 한다. 전장 프리셋의 시작 값을 정하는 자(MAP_BATTLE_PROPOSAL 3-5절).
"""
import sys,struct
from pathlib import Path
DEV=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(DEV/'San14Library'))
from collections import defaultdict
from statistics import median as med,quantiles
from origlib import scenario as S
def load(path):
    x=S.Scenario.__new__(S.Scenario);x.path=path;x.c=S.Container(path);h=x.c.header;x.body=x.c.body;n=S.u32(x.body,4)
    x.year=S.u16(h,0x1C8);x.month=h[0x1CD];x.name=S.s14.wstr(h,0x1A6,0x22);x.chain=S.walk_chain(x.body,0xe9a,S.STRIDES_CE);x.chunks={c.id:c for c in x.chain};return x
def rows(x):
    who=[r['force'] for r in x.table('corps')]   # bases·generals의 force는 군단 자리다. 세력은 corps[자리].force (2026-12-25: 군단을 세력으로 세어 성이 많은 세력을 작게 쟀음)
    b=[r for r in x.bases() if 1<=r['base']<=46 and r['force']];ga=[r for r in x.bases() if r['base']>=52 and r['force']]
    off=defaultdict(int);cities=defaultdict(list)
    for g in x.generals():
        if g['force'] and 1<=g['status']<=4:off[g['base']]+=1
    out=[]
    for r in b:cities[who[r['force']]].append(r)
    for f,l in cities.items():
        for r in l:out.append(dict(f=f,n=len(l),t=r['troops'],g=r['gold'],r=r['food'],o=off[r['base']],m=r['morale'],s=r['size']))
    return out,[r['troops'] for r in ga],46-len(b)
def show(tag,all_):
    print('##',tag)
    for lo,hi in((1,1),(2,3),(4,6),(7,12),(13,99)):
        l=[r for r in all_ if lo<=r['n']<=hi]
        if len(l)<4:continue
        q=lambda k:'/'.join(str(int(v)) for v in quantiles([r[k] for r in l],n=10,method='inclusive')[::2][:5])
        print(f"성 {lo}~{hi} ({len(l)}곳): 병사 10·30·50·70·90% {q('t')} | 금 {q('g')} | 군량 {q('r')} | 무장 {q('o')} 평균 {sum(r['o'] for r in l)/len(l):.1f}")
G=S.GAME/'0010_KO'
sets={'원작':[p for p in sorted(G.glob('scedaexce??.s14'))],'승리이':sorted((DEV/'legacy_sc'/'승리이').glob('*.s14'))}
for tag,ps in sets.items():
    A=[];gates=[];emp=[];spread=[]
    for p in ps:
        try:x=load(p);o,g,e=rows(x)
        except Exception as ex:print('못 읽음',p.name,repr(ex)[:80]);continue
        A+=o;gates+=g;emp.append(e);ft=defaultdict(int);fo=defaultdict(int)
        for r in o:ft[r['f']]+=r['t'];fo[r['f']]+=r['o']
        v=sorted(ft.values(),reverse=True);spread.append((x.name,x.year,len(v),e,v[0],v[1] if len(v)>1 else 0,int(med(v)),v[-1],sum(fo.values())//max(1,len(o))))
    print(tag,'시나리오',len(spread),'공백성 중앙',med(emp),'관문 병사 중앙',med(gates) if gates else '-')
    show(tag,A)
    for s in spread:print('  ',*s,sep=' | ')
