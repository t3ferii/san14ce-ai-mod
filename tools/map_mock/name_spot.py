# 새 땅으로 만든 전장에서 이름이 제자리에 있는지 본다(imjin1226-41)
#   uv run --no-project --with scipy --with numpy python -X utf8 tools/map_mock/name_spot.py <world.json> <전장 id …>
# 1. 성: real_places.json·real_tables.py에 적은 경위도를 지명 자료(gazetteer.txt)의 같은 묶음과 견준다. 1도 넘게 다르면 다른 고을이다(적벽의 도양·교양이 서로 바뀐 일)
#    같은 이름의 다른 고을은 SAME에 「이 전장에서 뜻하는 곳」을 적는다. 요동의 자리가 전하지 않는 부족 이름은 LOOSE
# 2. 섬·포구(요동): 성 자리로 섬의 경위도를 어림해, 이름이 1도 넘게 떨어졌으면 알리고 algo.js의 say에 적을 값을 준다
import json, re, subprocess, sys
from pathlib import Path
import numpy as np
from scipy.interpolate import RBFInterpolator as RBF
from scipy.optimize import linear_sum_assignment as match

HERE = Path(__file__).parent; sys.path.insert(0, str(HERE)); from real_tables import T
SAME = {'임성': '臨城(단양군, 권55 서성전)', '오정': '烏程(오군)', '유현': '攸縣(장사 남쪽)', '서현': '西縣(기산 북쪽)', '안양': '安陽(한중 동쪽)', '서성': '西城(한수 가)', '원록': '原鹿', '신양': '新陽(천수 북쪽)', '순양': '旬陽(한수 가)', '자몽': '紫蒙(유성 북서쪽)'}
LOOSE = set('마가부 우가부 구가부 저가부 소리부 미가부 궐기부 자몽 요락 송막 갈사 개마 해라 빈도 서개마 상은태 무차'.split())
ISLE = {a.split()[0]: tuple(map(float, a.split()[1:])) for a in """묘도 120.7 37.95/대흠도 120.83 38.3/소흠도 120.85 38.36/타기도 120.75 38.17/황성도 120.92 38.4/여순 121.2 38.8/대련만 121.7 38.95/장산도 122.65 39.28/광록도 122.35 39.17/
석성도 123.0 39.53/해양도 123.15 39.07/장자도 122.73 39.0/왕가도 123.1 39.45/신미도 124.9 39.55/가도 124.65 39.55/대화도 124.6 39.45/운무도 124.4 39.4/안주포 125.4 39.6/
살수구 125.25 39.55/대행도 124.3 39.9/비단섬 124.15 39.8/신도 124.2 39.7/국화도 120.8 40.45/필가산 121.05 40.8/북대하 119.5 39.75/지주도 119.95 39.7/웅악항 122.05 40.15/
선인도 121.95 40.1/백사만 121.8 39.95/영구항 122.2 40.65/영구 122.2 40.65/요구 122.1 40.75/보리도 118.85 39.1/월타 118.95 39.05/석구타 119.0 39.15/조비전 118.4 38.95/
유림포 119.2 39.3/갈석 119.2 39.6/답씨 121.75 39.1/와우도 125.2 38.7/덕도 125.0 38.72/자매도 124.95 38.6/석다도 124.9 38.95/하취라 125.0 38.5/청양도 124.95 38.8/
웅도 124.85 38.6/광량진 125.15 38.68/남포 125.4 38.7/남포항 125.35 38.68/석도 125.0 38.6/초도 124.85 38.52/능라도 125.8 39.03/몽금포 124.8 38.2/구월포 125.05 38.5/
초도항 124.85 38.52/백령도 124.7 37.95/대청도 124.7 37.8/제물포 126.6 37.45/강화도 126.45 37.7/덕적도 126.15 37.2/개주항 122.3 40.4/토성자 122.5 40.4/원산 127.45 39.2/
여도 127.65 39.3/신도리 127.5 39.2/웅도리 127.55 39.25/송전만 127.5 39.4/국도 127.9 39.15/흥남 127.65 39.8/서호 127.7 39.8/마양도 128.2 40.0/신포 128.2 40.05/
차호 128.7 40.2/성진 129.2 40.65/어대진 129.7 41.35/웅기 130.4 42.3/나진 130.3 42.2/서수라 130.6 42.25/타산도 120 39/소음도 121.8 38.7/묘도군도 120.7 38.1/
사문도 120.7 37.95/오호도 120.92 38.4/노철산 121.13 38.72/수리도 121.6 38.65/웅악구 122.05 40.15/오도 120.9 40.4/토해도 121.5 39.55/장흥도 121.4 39.55/봉명도 121.35 39.7/
고도 121.5 39.3/청양진 121 39/소장산도 122.68 39.2/대왕가도 123.1 39.44/녹도 123.75 39.75/고려성도 124 39.7/반성열도 124.75 39.5/압록하구 124.3 39.85/전진도 128 40/
양도 129.3 40.7/형제도 128 39.9/이도 127.6 39.35/저도 127.6 39.15/국섬 127.9 39.1/통천섬 127.95 39.0/총석정 127.9 39.05/화도 131 42.6/적도 130.5 42.25/
비파도 130.3 42.2/녹둔도 130.65 42.35/난도 130.55 42.2/대초도 130.3 42.15/울릉도 130.87 37.5""".replace('\n', '').split('/')}
PLAN = "const fs=require('fs'),a=require(process.argv[1]),b=s=>new Uint8Array(Buffer.from(s,'base64')),J=JSON.parse(fs.readFileSync(process.argv[2],'utf8')),o=J=>({...J,t:b(J.t),rim:b(J.rim),e:b(J.e),a0:J.a0?new Uint16Array(b(J.a0).buffer):new Uint16Array(48400),nw:J.new,jp:b(J.jp||'')}),W=o(J);for(const k in J)if(J[k]&&typeof J[k].t==='string')W[k]=o(J[k]);const B=a.BATTLES.find(x=>x.id===process.argv[3]);console.log(JSON.stringify(a.enlarge(W,B,B.k).places.map(p=>[p.n,p.c,p.k])))"
rows = json.loads((HERE / 'real_places.json').read_text(encoding='utf-8')); known = {}
for l in (HERE / 'gazetteer.txt').read_text(encoding='utf-8').splitlines():
    for m in re.finditer(r'([가-힣]+) (\d+(?:\.\d+)?) (\d+(?:\.\d+)?)', l): known.setdefault((l.split(':')[0], m[1]), (float(m[2]), float(m[3])))
far = lambda p, q: float(np.hypot((p[0] - q[0]) * .8, p[1] - q[1])); wrong = 0
for id in sys.argv[2:] if len(sys.argv) > 2 else []:
    if id not in rows: print(id, '새 땅 도구로 만든 전장이 아님'); continue
    liao = id.startswith('liao'); at = T.get(id, {}).get('at', {}); spot = {r[0]: tuple(at.get(r[0], r[7:9])) for r in rows[id] if r[1] == 16}; out = []
    for n, p in spot.items():
        g = [known[k] for k in ((('liao', n),) if liao else ((id, n), ('liao', n)) + ((('samguk', n),) if n != '평원' else ()) + ((('han', n), ('hanv', n)) if n not in ('신성', '강도') else ()) if id == 'goguryeo' else ((id, n), ('han', n), ('hanv', n))) if k in known]
        if g and n not in SAME and (d := min(far(p, q) for q in g)) > (2.6 if n in LOOSE else 1.2): out.append(f'{n} {d:.1f}도({p} / 자료 {g[0]})')
    wrong += len(out); print(f'{id} 자리가 다른 성', ' | '.join(out) or '없음')
    if not liao: continue
    P = json.loads(subprocess.run(['node', '-e', PLAN, str(HERE / 'algo.js'), sys.argv[1], id], capture_output=True, text=True, encoding='utf-8', check=True).stdout); xy = lambda c: (c % 220, c // 220 + (c % 220 & 1) * .5)
    C = [(xy(c), spot[n]) for n, c, k in P if k == 16 and n in spot]; f = RBF(np.array([c[0] for c in C], float), np.array([c[1] for c in C]), smoothing=3, kernel='linear')
    ports = [(n, c) for n, c, k in P if k == 18]; q = f(np.array([xy(c) for _, c in ports], float)); fixed = set(T[id].get('port', {})) | {r[0] for r in rows[id] if r[1] == 18}; bad = [i for i, (n, _) in enumerate(ports) if n not in fixed and (n not in ISLE or far(ISLE[n], q[i]) > 1)]
    print(f'{id} 자리가 다른 섬·포구', ' '.join(ports[i][0] for i in bad) or '없음'); wrong += len(bad)
    if bad:
        free = [n for n in ISLE if n not in {p[0] for p in P} | fixed] + [ports[i][0] for i in bad if ports[i][0] in ISLE]; D = np.array([[far(ISLE[n], q[i]) for n in free] for i in bad]); a, b = match(D ** 2)
        print('  say:', json.dumps([[free[j], ports[bad[i]][1] % 220, ports[bad[i]][1] // 220] for i, j in zip(a, b)], ensure_ascii=False, separators=(',', ':')))
sys.exit(1 if wrong else 0)
