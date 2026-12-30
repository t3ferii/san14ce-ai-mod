# -*- coding: utf-8 -*-
"""실제 해안선·산·강으로 전장의 땅을 칸으로 그린다(imjin1226-40). 여섯 땅(luoyang guandu chibi qishan·wuzhang liao238 liao246)이 함께 쓴다.
  uv run --no-project --with basemap-data --with numpy --with scipy --with pillow python -X utf8 tools/map_mock/real_land.py <작업 폴더> <전장 id>
표는 real_tables.py(물·산줄기·들)와 real_places.json(성·관문·나루의 이름, 원래 번호, 경위도)에만 적는다. 결과 = <작업 폴더>/<id>.json. world.json에는 real_put.js가 넣는다.

자리 맞춤: 경위도를 지도에 곧게 펴고, 성이 18칸 넘게 떨어질 때까지 작은 밀기를 되풀이한다. 밀 때마다 둘레의 땅(해안선·강·산줄기)도 함께 밀리므로
성은 늘 강의 바른 쪽에 서고 방위의 차례가 바뀌지 않는다. 땅이 접힌 곳은 끝에 세어 알려 준다(전체 28,900칸 가운데 수십 칸까지는 눈에 띄지 않는다)."""
import base64, gzip, heapq, json, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as nd
from scipy.interpolate import LinearNDInterpolator, NearestNDInterpolator
from scipy.spatial import cKDTree
import mpl_toolkits.basemap_data as bd
sys.path.insert(0, str(Path(__file__).parent)); from real_tables import OUTER, T as TABLE
Image.MAX_IMAGE_PIXELS = None
OUT, ID = Path(sys.argv[1]), sys.argv[2]; OUT.mkdir(parents=True, exist_ok=True); Q = TABLE[ID]; D = Path(list(bd.__path__)[0]); S, F, N, R3 = 220, 6, 48400, .866
FLAT, ROAD, SAND, MARSH, WOOD, LOW, MID, HIGH, PASS, FORD, RIVER, SEA, CRAG, CLIFF, RAPID = 1, 2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 14, 19, 20, 21
rows = json.loads((Path(__file__).parent / 'real_places.json').read_text(encoding='utf-8'))[ID]; at = Q.get('at', {}); port = Q.get('port', {})
pl = [dict(n=r[0], k=r[1], o=r[2], s=r[3], src=r[4], r=r[5], f=r[6], ll=at.get(r[0]) or port.get(r[0]) or tuple(r[7:9])) for r in rows if r[1] in (16, 17) or r[0] in port]
city, gates, ports = ([p for p in pl if p['k'] == k] for k in (16, 17, 18)); L0, L1, A0, A1 = Q['win']
# focus = (경도, 위도, 세기, 폭): 싸움의 중심을 크게 펴고 가장자리를 줄인다(사용자 2026-12-26 「같은 한반도여도 임진왜란은 남쪽중심 삼국가야는 북쪽 … 그느낌이 나야해」). 가로와 세로를 따로 늘려 방위의 차례는 그대로다
_u = np.linspace(-1, 2, 6001); _fo = Q.get('focus', ((L0 + L1) / 2, (A0 + A1) / 2, 0, .2))
def _lens(c): w = 1 + _fo[2] * np.exp(-((_u - c) / _fo[3]) ** 2 / 2); v = np.cumsum(w); i, j = np.interp([0, 1], _u, v); return (v - i) / (j - i)
_vx, _vy = _lens((_fo[0] - L0) / (L1 - L0)), _lens((A1 - _fo[1]) / (A1 - A0))
flat = lambda ll: np.c_[np.interp((np.asarray(ll, float)[:, 0] - L0) / (L1 - L0), _u, _vx) * 219 * R3, np.interp((A1 - np.asarray(ll, float)[:, 1]) / (A1 - A0), _u, _vy) * 219.5]   # 가로는 세로와 같은 자(칸의 폭 0.866)
# frame = {'box': 원작 지도에서 떠 올 네 변(왼 오른 위 아래 칸), 'at': [[경도, 위도, 원작 x, 원작 y]], 'soft': 부드러움}: 실제 경위도 대신 원작 지도의 구도로 편다(사용자 2026-12-29 「구도가 삼14랑 많이 다르게 비스듬하네」). focus는 쓰지 않는다
if 'frame' in Q:
    from scipy.interpolate import RBFInterpolator
    _q = Q['frame']; _x0, _x1, _y0, _y1 = _q['box']; _a = np.array(_q['at'], float); _p = np.c_[(_a[:, 2] - _x0) / (_x1 - _x0) * 219 * R3, (_a[:, 3] - _y0) / (_y1 - _y0) * 219.5]
    _inv = RBFInterpolator(_p, _a[:, :2], kernel='thin_plate_spline', smoothing=_q.get('soft', 60.)); _g = np.linspace(-.35, 1.35, 171); _gx, _gy = np.meshgrid(_g * 219 * R3, _g * 219.5); _gp = np.c_[_gx.ravel(), _gy.ravel()]; _ll = _inv(_gp)
    _fl, _fn = LinearNDInterpolator(_ll, _gp), NearestNDInterpolator(_ll, _gp)
    def flat(ll): ll = np.asarray(ll, float)[:, :2]; v = _fl(ll); m = np.isnan(v[:, 0]); v[m] = _fn(ll[m]) if m.any() else 0; return v
line = lambda s: [tuple(map(float, p.split())) if p[0].isdigit() or p[0] == '-' else p for p in s.split('/')]

# ── 1. 자리 맞춤 ──
C, G = flat([p['ll'] for p in city]), flat([p['ll'] for p in gates]) if gates else np.zeros((0, 2)); rng = np.random.default_rng(sum(map(ord, ID))); C += rng.normal(0, .15, C.shape)
wide = [[np.array([p[:2] for p in line(s)]), np.array([p[2] for p in line(s)])] for s in Q.get('wide', [])]
def dense(P, W, m=9): u = np.linspace(0, len(P) - 1, (len(P) - 1) * m + 1); i = np.arange(len(P)); return np.c_[np.interp(u, i, P[:, 0]), np.interp(u, i, P[:, 1])], np.interp(u, i, W)
wd = [dense(*w) for w in wide]; WP = flat(np.concatenate([w[0] for w in wd])) if wd else np.zeros((0, 2)); WW = np.concatenate([w[1] for w in wd]) if wd else np.zeros(0)
lakes = Q.get('lake', []); LP = flat([q[:2] for q in lakes]) if lakes else np.zeros((0, 2)); LW = np.array([(q[2] + q[3]) for q in lakes])
BANK = {n: i for i, n in enumerate(p['n'] for p in city) if n in Q.get('bank', ())}
WP, WW = np.r_[WP, LP], np.r_[WW, LW]; m0 = .35; g = np.linspace(-m0, 1 + m0, 171); gx, gy = np.meshgrid(g * 219 * R3, g * 219.5); M = np.c_[gx.ravel(), gy.ravel()]
nc, ng, nw = len(C), len(G), len(WP); P = np.r_[C, G, WP]; SG = 7.5; heavy = np.array([1.] * nc + [1.] * ng)
def hexd(d): a = np.abs(d[..., 0]) / R3; return np.maximum(a, np.abs(d[..., 1]) + a / 2)
need = np.full((nc + ng, nc + ng), 12.); need[:nc, :nc] = 19.0; need[nc:, nc:] = 10.5
tree0 = None
for it in range(1400):
    K = P[:nc + ng]; d = K[:, None] - K[None]; h = hexd(d); np.fill_diagonal(h, 1e9); lack = np.maximum(need - h, 0); e = np.linalg.norm(d, axis=2) + 1e-6; f = (d / e[..., None] * (lack * .3)[..., None]).sum(1); fw = np.zeros((nw, 2))
    if nw:
        d = K[:, None] - P[None, nc + ng:]; h = np.linalg.norm(d, axis=2); lk = np.maximum(WW[None] / 2 + np.r_[np.full(nc, 5.0), np.full(ng, 3.0)][:, None] - h, 0); j = lk.argmax(1); i = np.arange(len(K));
        for b in BANK.values(): big = np.flatnonzero(WW > 8); c_ = big[(h[b, big] - WW[big] / 2).argmin()]; j[b] = c_; lk[b] = 0; lk[b, c_] = (WW[c_] / 2 + 3.2 - h[b, c_]) * .8   # 강가에 서야 하는 성은 당기기도 한다
        v = d[i, j] / (h[i, j][:, None] + 1e-6) * lk[i, j][:, None] * .25; f += v; np.add.at(fw, j, -v * .6)
    lo, hi = np.r_[np.full(nc, 12.5), np.full(ng, 10.)], 219.5; f[:, 0] += np.maximum(lo * R3 - K[:, 0], 0) * .4 - np.maximum(K[:, 0] - (219 - lo) * R3, 0) * .4; f[:, 1] += np.maximum(lo - K[:, 1], 0) * .4 - np.maximum(K[:, 1] - (hi - lo), 0) * .4
    bad = lack.max(), len(K)
    f = np.r_[f, fw]; n = np.linalg.norm(f, axis=1); f *= np.minimum(1, .9 / (n + 1e-9))[:, None]; act = n > 1e-3
    if not act.any() or lack.max() < .35 and it > 200: break
    push = lambda q: np.exp(-((q[:, None, 0] - P[act][None, :, 0]) ** 2 + (q[:, None, 1] - P[act][None, :, 1]) ** 2) / (2 * SG * SG)) @ f[act]
    a, b = push(P), push(M); top = max(np.abs(a).max(), np.abs(b).max()); k = min(1, 1.4 / top); P = P + a * k; M = M + b * k
Z = M.reshape(171, 171, 2); da, db = np.diff(Z, axis=1)[:-1], np.diff(Z, axis=0)[:, :-1]; jac = da[..., 0] * db[..., 1] - da[..., 1] * db[..., 0]; print('자리 맞춤', it, '번 | 모자란 간격', round(float(bad[0]), 2), '| 접힌 칸', int((jac <= 0).sum()), [tuple((Z[:-1, :-1][q] / [R3, 1]).round().astype(int).tolist()) for q in list(zip(*np.nonzero(jac <= 0)))[:12]])
ll0 = _ll if 'frame' in Q else np.c_[np.interp(gx.ravel() / 219 / R3, _vx, _u) * (L1 - L0) + L0, A1 - np.interp(gy.ravel() / 219.5, _vy, _u) * (A1 - A0)]
to = LinearNDInterpolator(ll0 * [1, 1.0], M); warp = lambda ll: to(np.asarray(ll, float)[:, :2])   # 경위도 -> 지도
fx, fy = np.meshgrid(((np.arange(S * F) + .5) / F - .5) * R3, (np.arange(S * F) + .5) / F); q = np.c_[fx.ravel(), fy.ravel()]
back = LinearNDInterpolator(M, ll0)(q); m = np.isnan(back[:, 0]); back[m] = NearestNDInterpolator(M, ll0)(q[m]) if m.any() else 0; LL = back.reshape(S * F, S * F, 2)
half = np.where(np.mgrid[0:S, 0:S][1] % 2 == 0, .5, 0.); yy, xx = np.mgrid[0:S, 0:S]
cellp = lambda v: (lambda x: (x, int(np.clip(round(v[1] - (.5 if x % 2 == 0 else 0)), 0, S - 1))))(int(np.clip(round(v[0] / R3), 0, S - 1)))
for p, v in zip(city + gates, P): p['xy'] = v; p['c'] = cellp(v)
spot = {p['n']: p['xy'] for p in city + gates}

# ── 2. 뭍과 바다 ──
def shapes(name):
    raw = (D / (name + '_i.dat')).read_bytes()
    for l in (D / (name + 'meta_i.dat')).read_text().splitlines(): t = l.split(); o, k = int(t[5]), int(t[6]); yield int(t[0]), float(t[1]), np.frombuffer(raw[o:o + k], '<f4').reshape(-1, 2).astype(float)
if Q.get('sea'):
    lo, hi, la, lb, px = L0 - 5, L1 + 5, A0 - 4, A1 + 4, 160; im = Image.new('L', (int((hi - lo) * px), int((lb - la) * px))); dr = ImageDraw.Draw(im)
    for lev, area, s in sorted((v for v in shapes('gshhs') if v[0] == 1), key=lambda v: -v[1]):
        if s[:, 0].max() < lo or s[:, 0].min() > hi or s[:, 1].max() < la or s[:, 1].min() > lb or area < 900: continue
        dr.polygon([((a - lo) * px, (lb - b) * px) for a, b in s], fill=255)
    big = np.asarray(im) > 0; fine = big[np.clip(((lb - LL[..., 1]) * px).astype(int), 0, big.shape[0] - 1), np.clip(((LL[..., 0] - lo) * px).astype(int), 0, big.shape[1] - 1)]
else: fine = np.ones((S * F, S * F), bool)
def pool(a):
    o2 = np.zeros((S, S))
    for x in range(S): c = np.pad(a[:, x * F:(x + 1) * F].astype(float), ((0, F), (0, 0)), mode='edge'); o = F // 2 if x % 2 == 0 else 0; o2[:, x] = c[o:o + S * F].reshape(S, F * F).mean(1)
    return o2
land = pool(fine) >= .5; lon, lat = pool(LL[..., 0]), pool(LL[..., 1])
noise = lambda s: (lambda a: (a - a.mean()) / a.std())(nd.gaussian_filter(rng.standard_normal((S, S)), s)); N1, N3 = noise(1), noise(2.2); X, Y = xx * R3, yy + half
near = lambda v, r: np.hypot(X - v[0], Y - v[1]) < r
def oval(q, e=.16): v = warp([q[:2]])[0]; return ((X - v[0]) / (q[2] * R3)) ** 2 + ((Y - v[1]) / q[3]) ** 2 < 1 + N3 * e
def nb(x, y): o = -1 if x & 1 else 0; return [(a, b) for a, b in ((x, y - 1), (x, y + 1), (x - 1, y + o), (x - 1, y + o + 1), (x + 1, y + o), (x + 1, y + o + 1)) if 0 <= a < S and 0 <= b < S]
def dist(a, b): r = lambda p: p[1] - ((p[0] + (p[0] & 1)) >> 1); p, q = a[0] - b[0], r(a) - r(b); return max(abs(p), abs(q), abs(p + q))
def curve(pts, wig=1.):   # 줄을 지도에 옮기고 물굽이를 준다
    V = [spot[p] if p in spot else warp([at[p]])[0] if isinstance(p, str) else warp([p])[0] for p in pts]; o = []
    for k, (a, b) in enumerate(zip(V, V[1:])):
        l = np.hypot(*(b - a)) or 1; n = max(2, int(l * 3)); u = np.linspace(0, 1, n, endpoint=False); e = np.sin(u * np.pi * max(1, round(l / 11))) * wig * min(1, l / 9) * (1 if k % 2 else -1) * np.sin(u * np.pi) ** .5
        o.append(a + (b - a) * u[:, None] + np.c_[-(b - a)[1] * e, (b - a)[0] * e] / l)
    return np.concatenate(o + [V[-1][None]])
def cells(c):
    o = []
    for v in c:
        if not (-1 < v[0] < 219 * R3 + 1 and -1 < v[1] < 221): continue
        q = cellp(v)
        while o and o[-1] != q and dist(o[-1], q) > 1 and dist(o[-1], q) < 6: o.append(min(nb(*o[-1]), key=lambda c: dist(c, q)))
        if not o or o[-1] != q: o.append(q)
    return o
seaw = np.zeros((S, S), bool); wild = noise(6)
for s in Q.get('wide', []):
    pts = line(s); c = curve([p[:2] for p in pts], 2.2); w = np.interp(np.linspace(0, len(pts) - 1, len(c)), np.arange(len(pts)), [p[2] for p in pts])
    for v, r in zip(c, w): m = np.hypot(X - v[0], Y - v[1]) < r / 2 + np.clip(wild, -1.6, 1.6) * min(1.6, r * .09); seaw |= m
for q in lakes: seaw |= oval(q, .22)
for q in Q.get('land', []): land |= oval(q)
land &= ~seaw
for s in Q.get('strait', []):   # 해협 = '경도 위도 폭/…'. wide와 달리 성을 밀지 않고 바다만 판다: 다른 곳의 자리가 그대로다. 성 둘레의 땅은 남는다
    pts = line(s); c = curve([p[:2] for p in pts], 0)
    for v, r in zip(c, np.interp(np.linspace(0, len(pts) - 1, len(c)), np.arange(len(pts)), [p[2] for p in pts])): land &= ~(np.hypot(X - v[0], Y - v[1]) < r * R3 / 2)
for p in city: land |= near(p['xy'], 4.3 if p['n'] not in ('적벽', '오림') else 3.2)
for p in gates: land |= near(p['xy'], 2.4)

# ── 3. 땅의 갈래 ──
sr = np.asarray(Image.open(D / 'shadedrelief.jpg').convert('L'), np.float32); h, w = sr.shape; r, c = ((90 - lat) / 180 * h).astype(int), ((lon + 180) / 360 * w).astype(int); y0, y1, x0, x1 = r.min() - 12, r.max() + 12, c.min() - 12, c.max() + 12; sr = sr[y0:y1, x0:x1]
mu = nd.uniform_filter(sr, 7); rug = np.sqrt(np.maximum(nd.uniform_filter(sr * sr, 7) - mu * mu, 0))[r - y0, c - x0]; T = np.full((S, S), SEA, np.uint8); T[land] = FLAT; rl = rug / np.quantile(rug[land], .9) + N3 * .1 + N1 * .05
for q, t in zip(Q['q'], (LOW, MID, HIGH)): T[land & (rl > np.quantile(rl[land], q))] = t
T[(T == FLAT) & (N3 > 1.05)] = WOOD; walls = np.zeros((S, S), bool)
for k, t in (('flat', FLAT), ('low', LOW), ('sand', SAND), ('wood', WOOD), ('marsh', MARSH)):
    for q in Q.get(k, []): m = oval(q, .3) & land; T[m & (np.isin(T, (FLAT, WOOD, LOW)) if k != 'flat' else ~(T == SEA))] = t
T[land & (T == FLAT) & (N1 > 1.9)] = WOOD
# 원작 전장의 느낌(사용자 2026-12-26 「여남이 삼14일대에선 고산지대인데 평지로 바꾼거야?」): 성 둘레의 산·숲·늪은 원작 지형을 키운 옛 판에서 그대로 옮긴다. 물과 산줄기는 실제 자리의 것을 뒤에 얹는다
# <작업 폴더>/mood.json = {전장: {성: 25x25 지형 번호}} (real_mood.py가 만든다. 원작 자료에서 나온 것이라 저장소에 넣지 않는다)
MOOD = {n: np.array(v) for n, v in (json.loads((OUT / 'mood.json').read_text(encoding='utf-8')) if (OUT / 'mood.json').exists() else {}).get(ID, {}).items()}; _cx = np.array([p['xy'] for p in city]); _d = np.hypot(X[..., None] - _cx[:, 0], Y[..., None] - _cx[:, 1]); _n = _d.argmin(2); _r = _d.min(2)
for i, p in enumerate(city):
    if p['n'] in MOOD:
        m = (_n == i) & (_r < 10.5 + N3 * 1.5) & land; v = MOOD[p['n']][np.clip(np.round(Y - p['xy'][1]).astype(int) + 12, 0, 24), np.clip(np.round(X - p['xy'][0]).astype(int) + 12, 0, 24)]; m &= np.isin(v, (FLAT, WOOD, LOW, MID, HIGH, MARSH)); T[m] = v[m]
for wd_, s in Q.get('river', []):
    for x, y in cells(curve(line(s), 1.7)):
        for a, b in [(x, y)] + ([(x, y + 1)] if wd_ > 1 else []):
            if b < S and land[b, a]: T[b, a] = RIVER
for n, (rw, s) in Q.get('ridge', {}).items():
    c = curve(line(s), 1.1); PT = cells(c)
    for v in c[::2]: T[(np.hypot(X - v[0], Y - v[1]) < rw + N3 * .7) & land & ~np.isin(T, (RIVER, CRAG))] = HIGH
    for v in c[::2]: T[(np.hypot(X - v[0], Y - v[1]) < rw * .32 + N1 * .45) & land & (T == HIGH)] = CRAG
    for x, y in PT:
        if land[y, x]: T[y, x] = RAPID if T[y, x] == RIVER else CRAG; walls[y, x] = True
for p in city:
    m = (np.hypot(X - p['xy'][0], Y - p['xy'][1]) < (3 if p['n'] in MOOD else 6.5 + N3 * 1.2)) & land & np.isin(T, (MID, HIGH, CRAG)) & ~walls; T[m] = np.where(N3[m] > .7, WOOD, np.where(N3[m] > .2, LOW, FLAT))
    for q in [p['c']] + nb(*p['c']):
        land[q[1], q[0]] = True; walls[q[1], q[0]] = False
        if T[q[1], q[0]] != FLAT: T[q[1], q[0]] = FLAT

# fort = {성: [바깥 둑의 문 방향들, 안쪽 둑의 문 방향들]}(도, 0 = 동, 90 = 남): 참호와 둑을 두 겹 두른 요새(역경, 삼국지 권8 「圍塹十重」). 안에서 밖으로 평지, 둑(절벽), 참호(습지), 언덕, 둑, 참호. 바깥 문은 두 칸, 안쪽 문은 한 칸이고 방향이 어긋나 돌아서 들어간다. 셋째 값 [방향, 반각, 길이]를 적으면 그쪽은 둑 없이 열리고 가도가 나간다(뒤에서 돕는 길, 강은 여울이 된다)
for n_, (go_, gi_, *back_) in Q.get('fort', {}).items():
    p = next(p for p in city if p['n'] == n_); cx_, cy_ = p['c'][0] * R3, p['c'][1] + (.5 if p['c'][0] % 2 == 0 else 0); ring = {r: [(x, y) for y in range(S) for x in range(max(0, p['c'][0] - 9), min(S, p['c'][0] + 10)) if dist((x, y), p['c']) == r and not walls[y, x]] for r in range(2, 9)}
    ang = lambda q: np.degrees(np.arctan2(q[1] + (.5 if q[0] % 2 == 0 else 0) - cy_, q[0] * R3 - cx_)); gap = lambda q, g: abs((ang(q) - g + 180) % 360 - 180)
    for r, t in ((2, FLAT), (3, CLIFF), (4, MARSH), (5, LOW), (6, CLIFF), (7, MARSH), (8, MARSH)):
        for q in ring[r]:
            if land[q[1], q[0]] and (r < 8 or T[q[1], q[0]] in (FLAT, WOOD, LOW) and N3[q[1], q[0]] > -.3): T[q[1], q[0]] = t; walls[q[1], q[0]] = False
    for r, G_, k_ in ((3, gi_, 1), (6, go_, 2), (7, go_, 2), (8, go_, 2)):
        for g in G_:
            for q in sorted(ring[r], key=lambda q: gap(q, g))[:k_]: T[q[1], q[0]] = LOW if r in (3, 6) else FLAT
    for g, w_, len_ in back_:
        for r in range(2, 9):
            for q in ring[r]:
                if gap(q, g) < w_ and T[q[1], q[0]] in (CLIFF, MARSH, LOW): T[q[1], q[0]] = FLAT
        for v in np.linspace(1.5, len_, len_ * 3):
            x, y = cellp((cx_ + v * np.cos(np.radians(g)), cy_ + v * np.sin(np.radians(g))))
            if land[y, x] and not walls[y, x]: T[y, x] = FORD if T[y, x] in (RIVER, FORD) else ROAD

# ── 4. 물가와 나루 ──
lab, n = nd.label(~land, np.ones((3, 3))); size = nd.sum(~land, lab, range(1, n + 1)); keep = np.zeros((S, S), bool)
for k in range(1, n + 1):
    if size[k - 1] >= 60: keep |= lab == k
m = ~land & ~keep; land |= m; T[m] = MARSH; coast = [(x, y) for y in range(S) for x in range(S) if land[y, x] and any(keep[b, a] for a, b in nb(x, y))]; cs, openc = set(coast), set()
for p in ports:
    v = cellp(warp([p['ll']])[0]); L = [q for q in coast if q not in openc and not walls[q[1], q[0]] and 7 <= min(q[0], q[1], S - 1 - q[0], S - 1 - q[1]) and all(dist(q, u['c']) > 4 for u in city + gates)]; own = spot[p['r']]
    q = min(L, key=lambda q: dist(q, v)); p['c'] = q; openc |= {q, *[v for v in nb(*q) if v in cs][:2]}
    if dist(q, v) > 9: print('나루가 물가에서 멂', p['n'], v, q)
for x, y in coast:
    if (x, y) in openc: T[y, x] = RIVER if T[y, x] == RIVER else SAND
    elif T[y, x] in (MID, HIGH): T[y, x] = CLIFF if N3[y, x] > .6 else LOW
    elif T[y, x] == FLAT and N1[y, x] > .2: T[y, x] = SAND

# ── 5. 관문: 벽에 폭 한 칸의 고개를 낸다 ──
TURN, TH = Q.get('turn', {}), {}
def path(a, b): return cells(np.array([np.array([a[0] * R3, a[1] + (.5 if a[0] % 2 == 0 else 0)]) * (1 - u) + np.array([b[0] * R3, b[1] + (.5 if b[0] % 2 == 0 else 0)]) * u for u in np.linspace(0, 1, 40)]))
for p in gates:
    x, y = p['c']; box = lambda x, y, r: [(a, b) for b in range(max(0, y - r), min(S, y + r + 1)) for a in range(max(0, x - r), min(S, x + r + 1))]; g = min((q for q in box(x, y, 7) if walls[q[1], q[0]] and T[q[1], q[0]] != RAPID), key=lambda q: dist(q, (x, y)))
    W = np.array([(q[0] * R3, q[1] + (.5 if q[0] % 2 == 0 else 0)) for q in box(*g, 6) if walls[q[1], q[0]]]); W = W - W.mean(0); d = np.linalg.eigh(W.T @ W)[1][:, 0]   # 산줄기와 직각인 방향이 길이다
    e = TURN.get(p['n'], np.degrees(np.arctan2(d[1], d[0])) % 180); th = min((0, 30, 90, 150), key=lambda t: min(abs(t - e), 180 - abs(t - e))); d = np.array([np.cos(np.radians(th)), np.sin(np.radians(th))]); v = np.array([g[0] * R3, g[1] + (.5 if g[0] % 2 == 0 else 0)])
    for s in (-1, 1):
        for u in path(g, cellp(v + d * s * 5.2)): T[u[1], u[0]] = PASS if T[u[1], u[0]] != SEA else SEA; walls[u[1], u[0]] = False
    T[g[1], g[0]] = PASS; p['c'] = g; TH[p['n']] = th

sites = []   # site = {싸움터: (경도, 위도, 딸릴 성)}: 꼭 서야 하는 마을(k=15). 이름난 싸움터는 여기에 적는다
for n_, (a_, b_, own_) in Q.get('site', {}).items():
    v = cellp(warp([(a_, b_)])[0]); used = [u['c'] for u in gates + ports + sites]; q = min(((x, y) for y in range(max(6, v[1] - 9), min(S - 6, v[1] + 10)) for x in range(max(6, v[0] - 9), min(S - 6, v[0] + 10)) if land[y, x] and not walls[y, x] and T[y, x] not in (CRAG, CLIFF, RIVER, SEA, RAPID, PASS) and all(dist((x, y), u['c']) >= 5 for u in city) and all(dist((x, y), u) >= 4 for u in used)), key=lambda q: (dist(q, v), q))
    sites.append(dict(n=n_, c=q, k=15, o=0, s=0, f='', r=own_))
    if dist(q, v) > 4: print('싸움터가 멂', n_, v, q)

# ── 6. 자료 ──
places = [dict(n=p['n'], x=int(p['c'][0]), y=int(p['c'][1]), k=p['k'], s=p['s'] or 2, f=p['f'] if p['k'] == 16 else '', o=p['o'], r='' if p['k'] == 16 else p['r'] if p['k'] in (15, 17) else Q.get('home', {}).get(p['n'], ''), c=int(p['c'][1] * S + p['c'][0]), **({'th': int(TH[p['n']])} if p['k'] == 17 else {})) for p in city + gates + ports + sites]
near_c = cKDTree(np.array([p['xy'] for p in city])); _, i = near_c.query(np.c_[X.ravel(), Y.ravel()], k=min(4, nc)); w = 1 / (_ + 1e-3) ** 2; sx, sy = np.array([p['src'] % S for p in city], float), np.array([p['src'] // S for p in city], float)   # 원작 땅의 어디쯤인지(산출과 명승지가 쓴다)
src = np.clip(np.round((sy[i] * w).sum(1) / w.sum(1)), 0, S - 1).astype(int) * S + np.clip(np.round((sx[i] * w).sum(1) / w.sum(1)), 0, S - 1).astype(int)
names = []
for l in (Path(__file__).parent / 'gazetteer.txt').read_text(encoding='utf-8').splitlines():
    if l.split(':')[0] in (('liao',) if ID[:4] == 'liao' else ('han', 'hanv', ID)):
        for v in l.split(':', 1)[1].split('/'):
            v = v.split(); a, b = float(v[-2]), float(v[-1])
            if L0 - .5 < a < L1 + .5 and A0 - .5 < b < A1 + .5:
                u = warp([(a, b)])[0]
                if 0 <= u[0] < S * R3 and 0 <= u[1] < S: x, y = cellp(u); names.append([' '.join(v[:-2]).replace('!', ''), int(y * S + x)])
b64 = lambda a: base64.b64encode(np.ascontiguousarray(a).tobytes()).decode(); high = np.zeros((S, S), np.uint8); high[land] = np.select([T[land] == t for t in (LOW, MID, HIGH, CRAG, CLIFF)], [30, 60, 100, 130, 30], 8)
def around():   # 시작 전 화면의 둘레(500x375칸, 1 물 2~10 땅)
    U, V = np.meshgrid((np.arange(500) * 8 + 4 - 1634) * (S - 1) / 855, (np.arange(375) * 8 + 4 - 962) * (S - 1) / 1000); A = np.c_[xx.ravel(), Y.ravel(), np.ones(N)]; cx, cy = np.clip(U, 0, S - 1), np.clip(V, 0, S - 1); keep_ = np.exp(-(np.hypot(U - cx, V - cy) / 75) ** 2); g = []
    for v in (lon, lat): f = np.linalg.lstsq(A, v.ravel(), rcond=None)[0]; off = nd.gaussian_filter(v - (A @ f).reshape(S, S), 3, mode='nearest'); g.append(f[0] * U + f[1] * V + f[2] + keep_ * nd.map_coordinates(off, [cy, cx], order=1))
    mask = np.frombuffer(gzip.decompress((D / 'lsmask_5min_i.bin').read_bytes()), np.uint8).reshape(2160, 4320); r, c = np.clip(((g[1] + 90) * 12).astype(int), 0, 2159), ((g[0] + 180) * 12).astype(int) % 4320; dry = mask[r, c] > 0; dry = nd.binary_opening(nd.binary_closing(np.pad(dry, 3, mode='edge'), iterations=1), iterations=1)[3:-3, 3:-3] | dry & (nd.uniform_filter(dry.astype(float), 3) > .5)
    sf = np.asarray(Image.open(D / 'shadedrelief.jpg').convert('L').resize((3600, 1800), Image.BILINEAR), np.float32); m = nd.uniform_filter(sf, 7); rough = nd.gaussian_filter(np.sqrt(np.maximum(nd.uniform_filter(sf * sf, 7) - m * m, 0)), 4)[np.clip(((90 - g[1]) * 10).astype(int), 0, 1799), ((g[0] + 180) * 10).astype(int) % 3600]
    near = cKDTree(np.c_[g[0].ravel() * .82, g[1].ravel()]); zz, zx = np.mgrid[0:375, 0:500]   # 큰 강은 지도 밖에서도 이어진다
    for w in Q.get('outer', OUTER):   # outer = 이 전장만의 지도 밖 큰 강(지도 안을 다시 지나지 않게)
        q = np.array([list(map(float, v.split())) for v in w.split('/')]); k = np.arange(len(q)); t = np.linspace(0, len(q) - 1, len(q) * 60); q = np.c_[[nd.gaussian_filter1d(np.interp(t, k, q[:, i]), 26, mode='nearest') for i in range(3)]].T; b = nd.gaussian_filter1d(np.random.default_rng(len(q)).normal(size=(len(q), 2)), 11, axis=0); q[:, :2] += b / b.std() * .06; d, i = near.query(q[:, :2] * [.82, 1])
        for e, j, b in zip(d, i, q[:, 2]):
            x0, z0 = j % 500, j // 500
            if 'sink' in Q and w is OUTER[1]: x0, z0 = x0, z0 + sum(h * np.exp(-((x0 - c) / wd) ** 2) for c, wd, h in Q['sink'])   # 지도 모서리를 스치는 양자강은 지도 밖으로 조금 내려 끊기지 않게 한다(둘레 칸의 가운데, 폭, 내릴 칸)
            if e < .12: dry &= np.hypot(zx - x0, zz - z0) > max(b * .24, .8)
    o = np.where(dry, 2 + np.round(np.clip(rough / np.quantile(rough[dry], .97), 0, 1) * 8), 1).astype(np.uint8); ins = (U >= 0) & (U <= S - 1) & (V >= 0) & (V <= S - 1); u = np.clip(np.round(U).astype(int), 0, S - 1); v = np.clip(np.round(V - half[0, u]).astype(int), 0, S - 1); o[ins] = np.where(np.isin(T[v, u], (FORD, RIVER, SEA, RAPID)), 1, np.maximum(o, 2))[ins]; return o
off = [[int(np.dot(cellp(warp([q[:2]])[0]), (1, S))), q[2]] for q in Q.get('off', [])]
J = dict(around=b64(around()), W=S, H=S, X0=0, Y0=0, t=b64(T), rim=b64(np.zeros(N, np.uint8)), e=b64(high), wall=b64(walls.astype(np.uint8)), jp=b64(np.zeros(N // 8, np.uint8)), area=[None] * 344, city={}, new=[], gaz={}, src=b64(src.astype('<u2')), names=names, off=off, hist={ID: places, 'line': []})
(OUT / f'{ID}.json').write_text(json.dumps(J, ensure_ascii=False, separators=(',', ':')), encoding='utf-8'); mn = min((dist(a['c'], b['c']), a['n'], b['n']) for i, a in enumerate(city) for b in city[i + 1:]); print(ID, '성', nc, '관문', ng, '나루', len(ports), '| 최소 간격', mn, '| 넓은 물', int((T == SEA).sum()), '| 옛 고을 이름', len(names))
COL = np.zeros((25, 3), np.uint8); COL[list(range(1, 22))] = [(170, 184, 120), (205, 190, 140), (216, 198, 146), (128, 160, 112), (88, 124, 70), (60, 104, 66), (96, 90, 110), (150, 150, 100), (128, 120, 84), (108, 98, 74), (240, 200, 90), (130, 170, 190), (90, 140, 180), (84, 132, 170), (0, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0), (76, 60, 56), (60, 40, 50), (70, 120, 170)]
from PIL import ImageFont
im = Image.fromarray(np.repeat(np.repeat(COL[T], 5, 0), 5, 1)); dr = ImageDraw.Draw(im); ft = ImageFont.truetype('malgun.ttf', 15)
for p in places: X_, Y_ = p['x'] * 5 + 2, p['y'] * 5 + 2; dr.ellipse((X_ - 5, Y_ - 5, X_ + 5, Y_ + 5), fill={16: (230, 40, 40), 17: (255, 150, 0), 18: (30, 60, 220), 15: (255, 255, 255)}[p['k']]); dr.text((X_ + 6, Y_ - 9), p['n'], fill=(0, 0, 0), font=ft, stroke_width=2, stroke_fill=(255, 255, 255))
im.save(OUT / f'{ID}.png')
