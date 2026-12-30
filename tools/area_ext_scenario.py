# -*- coding: utf-8 -*-
"""지역 추가 시험용 편집 시나리오 만들기 (development/archive/docs_20261227/AREA_EXT.md 6절, 미완성 기능: 로컬 진단판 DLL만 읽는다).

원작 자료는 San14Library origlib로 읽기만 한다. 결과는 편집 시나리오 파일(.s14scn) 하나다.
  python -X utf8 tools/area_ext_scenario.py --scenario 4 --source 55 --area 344 --kind town --name "지역시험 1 마을" --out <파일>
  항구: --kind port --source <강가 땅이 있는 지역> --water <물 칸을 내줄 항구 지역>  (원작 항구 지역 = 강가 땅의 항구 칸 하나 + 물 칸)
  관문: --kind gate --source <길이 지나는 지역>  (관문 지역 + 거점 62. 벽 칸 3~5개, 각도 = 벽 방향. 자리는 길이 산 사이로 좁아지는 칸을 스스로 고른다)
칸을 내준 지역의 인구·상업·농업·건설 상한은 칸 수 비율로 나눠 합계를 그대로 둔다.
"""
import argparse,sys
from collections import deque
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT.parent/'San14Library'))
SIDE=220
KIND={'town':15,'gate':17,'port':18}
GROUND=set(range(1,12));WATER={13,14,24}
MOVABLE=set(range(1,15))|{19,20,21,24}
FIRST,LAST=344,499

def neighbors(h):
    x,y=h%SIDE,h//SIDE
    d=((0,-1),(1,-1),(1,0),(0,1),(-1,0),(-1,-1)) if x&1 else ((0,-1),(1,0),(1,1),(0,1),(-1,1),(-1,0))
    return [(y+b)*SIDE+x+a for a,b in d if 0<=x+a<SIDE and 0<=y+b<SIDE]

def steps(start,cells):
    """Distance from `start` inside `cells`."""
    out={start:0};q=deque([start])
    while q:
        h=q.popleft()
        for n in neighbors(h):
            if n in cells and n not in out:out[n]=out[h]+1;q.append(n)
    return out

def whole(start,cells):return start in cells and len(steps(start,cells))==len(cells)

def plan_land(terrain,cells,old,share):
    """(centre, cells of the new area). The new area grows from its centre; both parts stay in one piece."""
    far=steps(old,cells);best=None
    for c in sorted(cells):
        if c==old or terrain[c] not in GROUND or far.get(c,0)<4 or any(terrain[n] not in GROUND or n not in cells for n in neighbors(c)):continue
        mine=steps(c,cells-{old})
        order=sorted((h for h in mine if terrain[h] in MOVABLE and mine[h]<far.get(h,1<<30)),key=lambda h:(mine[h],h))
        part=set(steps(c,set(order[:max(1,int(len(cells)*share))])|{c}))
        if whole(old,cells-part) and (best is None or (len(part),far[c])>best[0]):best=((len(part),far[c]),c,part)
    return best and best[1:]

def plan_port(terrain,land,water,land_centre,port,share):
    """The port cell is taken from `land` (river bank), the other cells from the port area `water`."""
    best=None
    for c in sorted(land):
        ring=[n for n in neighbors(c) if n in water and terrain[n] in WATER]
        if c==land_centre or terrain[c] not in GROUND or len(ring)<2 or not whole(land_centre,land-{c}):continue
        far=steps(port,water);mine=steps(c,(water-{port})|{c});del mine[c]
        if far[ring[0]]<5:continue
        order=sorted((h for h in mine if terrain[h] in MOVABLE and mine[h]<far.get(h,1<<30)),key=lambda h:(mine[h],h))
        part=set(steps(c,set(order[:max(1,int(len(water)*share))])|{c}))
        if whole(port,water-part) and (best is None or (len(part),far[ring[0]])>best[0]):best=((len(part),far[ring[0]]),c,part)
    return best and best[1:]

# 원작 관문 열 곳의 벽 칸(중심의 이웃 순번)과 각도(지역 +0x70): 벽이 뻗은 방향의 각도다.
WALLS={(0,3):90,(0,1,3,4):60,(0,2,3,5):120,(1,2,4,5):180}
ROAD=2

def plan_gate(terrain,cells,old,share):
    """(centre, cells, wall ring numbers, angle): a road cell whose wall crosses the road and ends at the mountains."""
    far=steps(old,cells);best=None
    for c in sorted(cells):
        ring=neighbors(c)
        if terrain[c]!=ROAD or far.get(c,0)<4 or len(ring)<6 or any(n not in cells or terrain[n] not in MOVABLE for n in ring):continue
        for wall,angle in WALLS.items():
            free=[k for k in range(6) if k not in wall];walls=[ring[k] for k in wall]
            if not all(terrain[ring[k]] in GROUND for k in free) or not any(terrain[ring[k]]==ROAD for k in free[:len(free)//2]) or not any(terrain[ring[k]]==ROAD for k in free[len(free)//2:]):continue
            line=set(walls)|{c};ends={n for w in walls for n in neighbors(w) if n not in line and n not in ring}
            closed=sum(terrain[n]>=8 for n in ends)/max(1,len(ends))
            mine=steps(c,cells-{old})
            order=sorted((h for h in mine if terrain[h] in MOVABLE and mine[h]<far.get(h,1<<30)),key=lambda h:(mine[h],h))
            part=set(steps(c,set(order[:max(7,int(len(cells)*share))])|{c}))
            if line|set(ring)<=part and whole(old,cells-part) and (best is None or (closed,len(part))>best[0]):best=((closed,len(part)),c,part,wall,angle)
    return best and best[1:]+(best[0][0],)

def selftest():
    """Planner rules on a made-up map (no game data): 30x20 land, a river on the rows above it."""
    terrain=[0]*(SIDE*SIDE);land={y*SIDE+x for y in range(40,60) for x in range(40,70)};water={y*SIDE+x for y in range(36,40) for x in range(40,70)}
    for h in land:terrain[h]=1
    for h in water:terrain[h]=14
    old,port=55*SIDE+45,39*SIDE+42;terrain[old]=15;terrain[port]=18
    c,part=plan_land(terrain,land,old,0.45);assert c in part and part<land and whole(c,part) and whole(old,land-part) and len(part)<=len(land)*0.45
    c,part=plan_port(terrain,land,water,old,port,0.45);assert c in land and part-{c}<water and port not in part and whole(c,part) and whole(port,water-(part-{c}))
    for h in land:terrain[h]=10 if h//SIDE not in (49,50,51) else 1
    for x in range(40,70):terrain[50*SIDE+x]=ROAD
    old=50*SIDE+41;terrain[old]=15;c,part,wall,angle,closed=plan_gate(terrain,land,old,0.45)
    assert terrain[c]==ROAD and angle==WALLS[wall] and whole(c,part) and whole(old,land-part) and {neighbors(c)[k] for k in wall}<part and closed>0.5
    assert all(h in neighbors(n) for h in (0,SIDE*50+50,SIDE*50+51) for n in neighbors(h));print('area_ext_scenario selftest passed')

def main():
    if sys.argv[1:]==['--selftest']:return selftest()
    p=argparse.ArgumentParser();p.add_argument('--scenario',type=int,required=True);p.add_argument('--source',type=int,required=True)
    p.add_argument('--area',type=int,default=FIRST);p.add_argument('--kind',choices=KIND,default='town');p.add_argument('--share',type=float,default=0.45)
    p.add_argument('--base',type=int,default=62);p.add_argument('--water',type=int,default=0);p.add_argument('--name',required=True);p.add_argument('--out');a=p.parse_args()
    if not FIRST<=a.area<=LAST:raise SystemExit(f'새 지역 번호는 {FIRST}~{LAST}입니다')
    from origlib import load_fixdata,load_map,load_scenario
    fx=load_fixdata();m=load_map();sc=load_scenario(a.scenario);src=fx['area'][a.source];reg=sc.table('region')[a.source]
    terrain=[m.cell(i)['terrain'] for i in range(SIDE*SIDE)];area=[m.cell(i)['area'] for i in range(SIDE*SIDE)]
    of=lambda n:{i for i in range(SIDE*SIDE) if area[i]==n}
    giver=a.water if a.kind=='port' else a.source
    gsrc=fx['area'][giver];cells=of(giver);old=gsrc['center_cell']
    wall,angle=(),0
    if a.kind=='gate':
        got=plan_gate(terrain,cells,old,a.share)
        if got:print(f'  벽 칸 순번 {got[2]}, 각도 {got[3]}, 벽 끝이 산·험지인 비율 {got[4]:.2f}');wall,angle,got=got[2],got[3],got[:2]
    else:got=plan_port(terrain,of(a.source),cells,src['center_cell'],old,a.share) if a.kind=='port' else plan_land(terrain,cells,old,a.share)
    if not got:raise SystemExit('조건에 맞는 중심 칸이 없습니다')
    centre,part=got;given=part&cells;part_n,all_n=len(given),len(cells)
    assert whole(centre,part) and whole(old,cells-part)
    touch={area[n] for h in part for n in neighbors(h) if area[n] and n not in part}
    print(f"중심을 내줄 지역 {a.source} {src['name']} (도시 {fx['city'][src['base']]['name']}, 처음 세력 {reg['initial_force']}), 칸을 내줄 지역 {giver} {gsrc['name']} {all_n}칸 중심 ({old%SIDE},{old//SIDE})")
    print(f"새 지역 {a.area}: {len(part)}칸, 중심 {centre} ({centre%SIDE},{centre//SIDE}) 원래 지형 {terrain[centre]}, 이웃 지역 {sorted(touch)}")
    split=lambda v:(v-v*part_n//all_n,v*part_n//all_n)
    lines=['san14-scenario 2','name '+a.name,'intro 지역 추가 시험입니다.',f'base {a.scenario}',f'areacreate {a.area} {centre|(KIND[a.kind]<<16)} {a.source}']
    if a.kind=='gate':lines.append(f'basecreate {a.base|(6<<8)|(sum(1<<k for k in wall)<<16)} {centre|(angle<<16)} {a.area}')
    reg=sc.table('region')[giver]
    lines+=[f'hexarea {h} {a.area} {giver}' for h in sorted(part-{centre})]
    lines+=[f'areafield {a.area} 1 {reg["security"]}',f'areafield {a.area} 5 {gsrc["barracks_ref"]}']
    for field,value in ((0,reg['population']),(2,gsrc['build_cap']),(3,gsrc['commerce_ref']),(4,gsrc['agri_ref'])):
        keep,give=split(value);print(f'  값 {field}: {value} -> {keep} + {give}')
        lines+=[f'areafield {giver} {field} {keep}',f'areafield {a.area} {field} {give}']
    if a.out:Path(a.out).write_text('\n'.join(lines)+'\n',encoding='utf-8',newline='\n');print('저장:',a.out)

if __name__=='__main__':main()
