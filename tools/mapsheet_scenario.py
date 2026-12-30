# -*- coding: utf-8 -*-
"""지도 통째 바꾸기 전에 확인할 시험 시나리오 만들기 (docs/MAP_WORLD_PROPOSAL.md 2절 「먼저 알아낼 것」 1·2, map1223-11).

원작 자료는 San14Library origlib로 읽기만 한다. 결과는 편집 시나리오(.s14scn) 하나다. 있는 파일은 덮어쓰지 않는다.
  far    성 N곳을 먼 마을 영역과 통째로 맞바꾼다. 성 번호는 그대로 두고 칸 소속·중심·소속 성만 바뀐다(지형 그림은 성·마을 자리만).
  paint  지나갈 수 있는 땅은 다른 땅으로, 못 가는 칸은 다른 못 가는 칸으로 모두 칠한다. 물·거점·영역·길 이음은 그대로다(다시 그리는 시간만 잰다).
  uv run --no-project python -X utf8 tools/mapsheet_scenario.py far --scenario 4 --cities 40 --name "지도시험 1 성 옮기기" --out <파일>
"""
import argparse,heapq,random,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT.parent/'San14Library'));sys.path.insert(0,str(ROOT/'tools'))
from area_ext_scenario import SIDE,neighbors
N=SIDE*SIDE
TOWN,CITY=15,16
GROUND=set(range(1,12))          # centre_ground: 거점 중심이 될 수 있는 땅
BLOCKED=set(range(19,24))        # impassable_terrain
ORDINARY=range(1,47)             # 47~51은 이민족 성

def hex_distance(a,b):
    ax,ay,bx,by=a%SIDE,a//SIDE,b%SIDE,b//SIDE
    # 짝수 열이 반 칸 아래(area_ext_scenario.neighbors와 같은 배열)
    az=ay-(ax+(ax&1))//2;bz=by-(bx+(bx&1))//2
    dx,dz=ax-bx,az-bz
    return max(abs(dx),abs(dz),abs(dx+dz))

def load(number):
    from origlib import load_fixdata,load_map,load_scenario
    fx,m,sc=load_fixdata(),load_map(),load_scenario(number)
    return fx['area'],fx['city'],[m.cell(i)['terrain'] for i in range(N)],[m.cell(i)['area'] for i in range(N)],sc

def nearest_city(terrain,area,centre,homes):
    """영역마다 걸어서(물 포함) 가장 가까운 성. homes = {성 번호: 중심 칸}."""
    dist=[1<<30]*N;own=[0]*N;q=[]
    for b,c in homes.items():dist[c]=0;own[c]=b;heapq.heappush(q,(0,c))
    while q:
        d,h=heapq.heappop(q)
        if d>dist[h]:continue
        for n in neighbors(h):
            if terrain[n] in BLOCKED:continue
            step=d+(1 if terrain[n]<8 else 2)
            if step<dist[n]:dist[n]=step;own[n]=own[h];heapq.heappush(q,(step,n))
    return {a:own[c] for a,c in centre.items()}

def far(a):
    areas,cities,terrain,area,sc=load(a.scenario)
    cells={}
    for h in range(N):
        if area[h]:cells.setdefault(area[h],[]).append(h)
    centre={i:areas[i]['center_cell'] for i in cells}
    seat={}                                      # 성 번호 -> 성이 선 영역
    for i,c in centre.items():
        if terrain[c]==CITY:seat[areas[i]['base']]=i
    towns=[i for i,c in centre.items() if terrain[c]==TOWN]
    def spot(j):
        """새 성 자리: 일곱 칸이 모두 그 마을 영역의 걸을 수 있는 땅이고 옛 마을 칸을 피한다."""
        own=set(cells[j]);best=None
        for c in cells[j]:
            ring=neighbors(c)
            if len(ring)<6 or any(h not in own or terrain[h] not in GROUND for h in [c]+ring):continue
            key=(hex_distance(c,centre[j]),c)
            if best is None or key<best:best=key
        return best and best[1]
    spots={j:s for j in towns if (s:=spot(j)) is not None}
    rng=random.Random(a.seed);best=None
    for _ in range(200):                         # 거리 합이 가장 큰 배치
        order=[b for b in ORDINARY if b in seat];rng.shuffle(order);order=order[:a.cities]
        fixed=[centre[seat[b]] for b in seat if b not in order];used=set();pair={}
        for b in order:
            old=centre[seat[b]];pick=None
            for j,c in spots.items():
                if j in used or hex_distance(old,c)<a.least or any(hex_distance(c,f)<a.space for f in fixed):continue
                key=(hex_distance(old,c)+rng.random()*60,j)
                if pick is None or key>pick:pick=key
            if not pick:break
            j=pick[1];used.add(j);pair[b]=j;fixed.append(spots[j])
        if len(pair)<len(order):continue
        total=min(hex_distance(centre[seat[b]],spots[j]) for b,j in pair.items())
        if best is None or total>best[0]:best=(total,pair)
    if not best:raise SystemExit('조건에 맞는 배치가 없습니다. --least 나 --space 를 줄이세요')
    pair=best[1];lines=[];now=list(area);ground=list(terrain);mid=dict(centre)
    for b,j in sorted(pair.items()):
        i=seat[b];old,new=centre[i],spots[j];keep=[old]+neighbors(old);town=centre[j]
        assert all(terrain[h]==CITY and area[h]==i for h in keep)
        for h in cells[i]:
            if h not in keep:lines.append(f'hexarea {h} {j} {i}');now[h]=j
        for h in cells[j]:
            if h!=town:lines.append(f'hexarea {h} {i} {j}');now[h]=i
        fill=terrain[new];lines.append(f'areamove {i} {new} {fill}')
        for h in keep:lines.append(f'hexarea {h} {j} {i}');now[h]=j;ground[h]=fill
        lines.append(f'areamove {j} {old} {fill}');lines.append(f'hexarea {town} {i} {j}');now[town]=i
        for h in [new]+neighbors(new):ground[h]=CITY
        ground[town]=fill;ground[old]=TOWN;mid[i],mid[j]=new,old
    homes={b:mid[i] for b,i in seat.items()}
    near=nearest_city(ground,now,mid,{b:c for b,c in homes.items() if b in ORDINARY})
    count={}
    for i in sorted(mid):
        b=areas[i]['base']
        if b not in ORDINARY or i in seat.values():continue
        to=near[i] or b;count[to]=count.get(to,0)+1
        if to!=b:lines.append(f'areabase {i} {to} 0')
    d=sorted(hex_distance(centre[seat[b]],spots[j]) for b,j in pair.items())
    gap=sorted(min(hex_distance(homes[x],homes[y]) for y in homes if y!=x) for x in homes)
    print(f'성 {len(pair)}곳 옮김: 거리 {d[0]}~{d[-1]}칸(가운데 {d[len(d)//2]}), 성 사이 가장 가까운 거리 {gap[0]}칸, 딸린 영역 {min(count.values())}~{max(count.values())}개, 딸린 영역이 없는 성 {sum(b not in count for b in homes if b in ORDINARY)}곳')
    print('  '+', '.join(f"{b} {cities[b]['name']}→{areas[j]['name']}" for b,j in sorted(pair.items())))
    return lines

def paint(a):
    _,_,terrain,_,_=load(a.scenario);out=[];swap={19:20,20:19,21:19,22:20,23:20}
    for h,t in enumerate(terrain):
        if t in swap:out.append((h,swap[t]))
        elif t in GROUND:out.append((h,{1:3,2:1,3:1,4:5,5:4,6:1,7:1,8:9,9:8,10:8,11:1}[t]))
    print(f'칠한 칸 {len(out)} / {N}')
    return [f'terrain {h} {t} 0' for h,t in out]

def main():
    p=argparse.ArgumentParser();p.add_argument('kind',choices=('far','paint'));p.add_argument('--scenario',type=int,default=4)
    p.add_argument('--cities',type=int,default=40);p.add_argument('--least',type=int,default=60);p.add_argument('--space',type=int,default=9);p.add_argument('--seed',type=int,default=1)
    p.add_argument('--name',required=True);p.add_argument('--out',required=True);a=p.parse_args()
    out=Path(a.out)
    if out.exists():raise SystemExit(f'이미 있는 파일입니다: {out}')
    lines=['san14-scenario 2','name '+a.name,'intro 지도 통째 바꾸기 시험입니다.',f'base {a.scenario}']+(far if a.kind=='far' else paint)(a)
    out.write_text('\n'.join(lines)+'\n',encoding='utf-8',newline='\n');print('저장:',out,len(lines),'줄')

if __name__=='__main__':main()
