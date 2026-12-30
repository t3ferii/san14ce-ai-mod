# -*- coding: utf-8 -*-
"""삼국시대 전장(samguk)의 칸 지형(imjin1226-36): 만주·한반도·화북. build_samguk.py가 쓴 fine.npz를 읽는다.
  uv run --no-project --with basemap-data --with numpy --with scipy --with pillow python -X utf8 tools/map_mock/samguk_land.py <폴더> [world.json]
성·관문·항구·산줄기·강은 아래 표에만 적는다. 자리는 모두 칸(가로 세로)이고, 강만 경위도다. world.json을 주면 그 안의 sg 자리에 넣는다."""
import base64, gzip, heapq, json, sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy import ndimage as nd
from scipy.spatial import cKDTree
import mpl_toolkits.basemap_data as bd
Image.MAX_IMAGE_PIXELS = None
OUT = Path(sys.argv[1]); D = Path(list(bd.__path__)[0]); S, F, N = 220, 6, 48400
FLAT, ROAD, SAND, MARSH, WOOD, LOW, MID, HIGH, PASS, FORD, RIVER, SEA, CRAG, CLIFF, RAPID = 1, 2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 14, 19, 20, 21

# ── 표 ──
CITY = """
국내성 135 74 고구려|졸본 117 71 고구려|신성 96 58 고구려|남소성 112 48 고구려|부여성 117 22 고구려|개마 154 73 고구려|북옥저 193 71 고구려|박작성 101 91 고구려|안주성 120 90 고구려|평양성 118 108 고구려|수곡성 131 120 고구려|비열홀 155 110 고구려|옥저 160 92 고구려
동부여 199 46 동부여|속말 143 41 말갈|우두 157 129 말갈|숙신 171 23|거란 38 38|실위 78 27|비사성 56 108|식성 106 126|국원 160 146|울릉도 205 124
위례성 142 142 백제|관미성 125 135 백제|웅진 137 160 백제|완산 138 177 백제|고사부리 121 175 백제|발라 128 192 백제|복홀 145 194 마한|탐라 124 212 탐라
금성 195 167 신라|사벌 161 163 신라|고타 178 157 신라|실직 188 144 신라|하슬라 177 131 신라|대가야 166 179 대가야|안라가야 171 194 대가야|금관가야 188 183 금관가야
중산 9 120 후연|업 10 156 후연|청하 22 141 후연|발해 26 121 후연|계 15 100 후연|영지 32 95 후연|용성 30 64 후연|도하 47 70 후연|요동성 74 74 후연|현도성 78 55 후연|안시성 68 93 후연
평성 9 64 북위|운중 9 45 북위|활대 9 175 후연
광고 38 154 동진|동래 57 141 동진|낭야 40 178 동진|연주 26 168 동진|하비 31 192 동진|소패 13 193 동진|광릉 43 208 동진
"""
GATE = '죽령 171 151 고타|계립령 162 154 국원|추풍령 152 164 웅진|팔량치 152 180 완산|대관령 173 138 하슬라|철령 153 121 비열홀|설한령 145 80 국내성|망파령 122 76 졸본|관마장 134 62 국내성|마천령 81 85 요동성|거용관 14 82 계|노룡새 28 83 영지|임유관 36 84 영지|대현관 42 166 광고|대야성 160 180 대가야'
PORT = """
마석진 50 115 1 비사성|요하구 59 87 1 안시성|안평구 98 99 1 박작성|남포 107 118 2 평양성|장산곶 91 132 1 식성|교동도 115 139 1 관미성|한나루 129 148 2 위례성|당항성 128 151 1 웅진|기벌포 127 167 2 웅진
죽막동 116 178 1 고사부리|회진 119 190 1 발라|고이도 118 196 1 발라|녹동 147 200 1 복홀|골포 177 190 1 안라가야|가락포 187 187 2 금관가야|율포 199 174 1 금성|근오지 199 161 1 금성|오분진 191 149 1 실직|안인진 183 139 1 하슬라
덕원포 159 113 1 비열홀|신포 171 99 1 옥저|부거 202 80 1 북옥저|산지포 122 207 1 탐라|독로 188 197 1 금관가야|명월포 114 210 1 탐라|독도 214 139 1 울릉도|우산국 199 126 1 울릉도
봉래 55 135 1 동래|성산 73 142 1 동래|낭야대 47 172 1 낭야|해릉 53 205 1 광릉|갈석 37 92 1 영지|연진 47 78 1 도하|표유진 31 126 1 발해
"""
FAR = {'독도', '독로', '우산국', '교동도'}   # 성까지 뭍길을 내지 않는 나루
FIELD = """
개모성 79 66 요동성|백암성 83 73 요동성|수산 67 79 요동성|양수 76 81 요동성|통정진 65 70 요동성|건안성 63 89 안시성|주필산 75 91 안시성|토산 65 97 안시성|영성자 67 86 안시성
목저성 104 62 신성|창암성 99 65 신성|고이산 100 52 신성|귀단성 90 62 신성|환도산성 130 69 국내성|우산 141 70 국내성|마선구 128 79 국내성|임강 140 80 국내성|두눌 135 67 국내성
치양성 121 127 수곡성|도곤성 125 118 수곡성|패수진 137 126 수곡성|석현성 134 131 관미성|청목령 126 128 관미성|쌍현성 132 138 관미성|혈구 119 141 관미성|고목근 119 134 관미성
아단성 147 136 위례성|횡악 140 134 위례성|사성 149 143 위례성|한산 145 149 위례성|미추홀 133 144 위례성|탄금대 155 141 국원|장미산 154 150 국원|목계 166 143 국원|달천 161 152 국원
달구벌 180 171 금성|압독 187 173 금성|명활산 200 169 금성|선도산 189 164 금성|독산 194 159 금성|낭산 196 174 금성|삽량 191 177 금성|감문 156 168 사벌|함녕 164 157 사벌|일선 169 166 사벌|급벌산 176 151 고타
주산 160 174 대가야|개산포 173 175 대가야|기문 156 182 대가야|다라 166 184 대가야
황산벌 139 168 웅진|탄현 145 166 웅진|사비 131 165 웅진|관산성 147 159 웅진|대목악 139 153 웅진|살수 121 97 안주성|매소성 149 129 위례성|간성 168 126 하슬라|수암 63 103 비사성|대흑산 58 100 비사성|득리사 51 108 비사성|장하 58 104 비사성|탁순 181 180 금관가야|대성동 188 177 금관가야|봉황대 193 184 금관가야|말이산 166 190 안라가야|고자국 167 196 안라가야|칠원 176 187 안라가야
백마진 15 171 활대|유대 15 181 활대|창원 8 182 활대|여양 7 169 활대|한단 8 149 업|탕음 14 163 업|안양 16 155 업|거멸수 44 152 광고|임치 31 153 광고|임구 38 160 광고
백등산 15 60 평성|참합피 15 70 평성|상곡 11 77 평성|침미다례 124 199 발라|성산봉 132 210 탐라|한라 124 209 탐라|고량부 128 214 탐라
"""
RIDGE = {   # 이어진 험산. 관문 말고는 넘지 못한다. 이름: [폭, 칸의 줄]
 '태백': [2.4, '160 121/166 127/171 135/176 142/181 149'], '소백': [2.4, '181 149/171 151/162 154/154 160/151 168/151 177/153 186/156 191'], '철령': [2.1, '143 119/152 121/160 121'],
 '낭림': [2.6, '147 60/146 72/144 84/141 96/140 104'], '노령': [2.2, '147 60/140 60/133 62/126 63/122 68/121 77/122 83'], '천산': [2.3, '65 104/71 98/77 90/83 82/88 75/92 70'],
 '연산': [2.4, '0 80/8 82/16 82/22 85/28 83/33 84/40 84'], '황강': [1.6, '152 173/157 175/160 179/161 184/162 189/163 195'], '대현': [1.9, '26 160/33 164/42 166/50 164/56 162'], '장백': [2.8, '147 60/157 55/168 53/179 55/190 59']}
RIVER_LL = {   # 경위도
 '요하': '123.5 43.4/123.6 42.8/123.0 42.2/122.7 41.6/122.2 41.1/122.0 40.7', '혼하': '125.0 42.1/124.2 41.95/123.4 41.75/122.8 41.35/122.3 41.05', '태자하': '124.3 41.35/123.5 41.33/122.9 41.2/122.4 41.0',
 '압록강': '127.6 41.45/126.9 41.75/126.2 41.05/125.6 40.75/124.9 40.45/124.4 40.05', '두만강': '128.9 42.05/129.7 42.45/129.9 42.95/130.4 42.75/130.7 42.3', '송화강': '127.0 43.0/126.7 43.7/126.3 44.5/125.8 45.0', '대릉하': '119.8 41.5/120.6 41.7/121.2 41.4/121.4 40.95',
 '난하': '117.4 41.4/118.2 40.6/118.8 39.9/119.2 39.5', '청천강': '126.8 40.4/126.2 40.0/125.7 39.65/125.3 39.6', '대동강': '126.8 39.8/126.4 39.35/125.9 39.1/125.6 38.8/125.2 38.7', '예성강': '126.6 38.7/126.4 38.3/126.4 37.95',
 '한강': '128.6 37.2/128.0 37.05/127.6 37.35/127.2 37.55/126.9 37.55/126.6 37.75', '북한강': '127.9 38.2/127.7 37.85/127.3 37.55', '금강': '127.55 36.42/127.2 36.45/126.95 36.1/126.7 36.0', '영산강': '126.95 35.3/126.75 35.05/126.5 34.8', '낙동강': '128.8 36.65/128.25 36.45/128.35 35.95/128.4 35.45/128.85 35.4/128.95 35.1',
 '대수': '113.9 40.0/115.4 40.2/116.2 39.85/117.0 39.4/117.7 38.95', '호타하': '113.8 38.3/115.0 38.2/116.2 38.3/117.4 38.6'}
RIVER_XY = {'황하': '0 169/8 167/16 162/22 153/29 147/36 139/39 132', '제수': '18 176/24 161/31 146', '사수': '20 172/19 184/27 196/35 200/47 199'}
ROADS = ('업 청하 발해 계 영지 임유관 도하 요동성', '업 활대 소패 하비 광릉', '업 중산 계 거용관 평성 운중', '영지 노룡새 용성 도하', '용성 거란', '활대 연주 하비', '연주 낭야', '광고 대현관 낭야 하비', '광고 청하', '광고 동래', '요동성 현도성 신성 남소성 부여성', '요동성 마천령 박작성 안주성 평양성 수곡성 관미성 위례성', '요동성 안시성 비사성', '신성 졸본 망파령 국내성 설한령 개마 옥저',
         '남소성 관마장 국내성', '국내성 안주성', '평양성 식성', '평양성 비열홀 옥저 북옥저 동부여', '비열홀 철령 우두 위례성', '비열홀 하슬라 실직 금성', '우두 국원', '하슬라 대관령 국원 위례성', '위례성 웅진 완산 고사부리 발라 복홀', '웅진 추풍령 사벌 금성', '국원 계립령 사벌 대가야 금관가야 안라가야', '금관가야 금성', '국원 죽령 고타 사벌', '고타 금성', '완산 팔량치 대야성 대가야', '완산 복홀', '남소성 속말 숙신', '속말 동부여', '현도성 실위')
MARSHES = ((61, 76, 6, 9), (58, 82, 4, 4), (31, 134, 3, 5), (22, 178, 3, 4), (45, 199, 4, 4))   # 요택, 요하 어귀, 황하 어귀, 대야택, 회수 어귀
LANDS = ((170, 191, 10, 6), (118, 174, 6, 7), (147, 193, 8, 6), (187, 183, 7, 4), (131, 146, 4, 3), (201, 165, 3, 5), (124, 194, 8, 6), (59, 141, 7, 5), (54, 110, 5, 5))   # 거점이 설 만큼 넓힌 곶

Z = np.load(OUT / 'fine.npz')
def pool(a, how=np.mean):
    out = np.zeros((S, S))
    for x in range(S):
        c = np.pad(a[:, x * F:(x + 1) * F].astype(float), ((0, F), (0, 0)), mode='edge'); o = F // 2 if x % 2 == 0 else 0
        out[:, x] = how(c[o:o + S * F].reshape(S, F * F), axis=1)
    return out
iso = pool(Z['names'] > 0) >= .5; land = (pool(Z['land']) >= .5) | iso; lon, lat = pool(Z['lon']), pool(Z['lat'])
yy, xx = np.mgrid[0:S, 0:S]; half = np.where(xx % 2 == 0, .5, 0.)
rng = np.random.default_rng(391); noise = lambda s: (lambda a: (a - a.mean()) / a.std())(nd.gaussian_filter(rng.standard_normal((S, S)), s)); N1, N3 = noise(1), noise(2.2)
def oval(x, y, rx, ry, e=.16): return ((xx - x) / rx) ** 2 + ((yy + half - y) / ry) ** 2 < 1 + N3 * e
for q in LANDS: land |= oval(*q)
def nb(x, y):
    o = -1 if x & 1 else 0
    return [(a, b) for a, b in ((x, y - 1), (x, y + 1), (x - 1, y + o), (x - 1, y + o + 1), (x + 1, y + o), (x + 1, y + o + 1)) if 0 <= a < S and 0 <= b < S]
def dist(a, b):
    r = lambda p: p[1] - ((p[0] + (p[0] & 1)) >> 1); p, q = a[0] - b[0], r(a) - r(b); return max(abs(p), abs(q), abs(p + q))
def path(P):   # 꺾은선을 끊김 없이 이어진 칸으로
    out = []
    for a, b in zip(P, P[1:]):
        for u in np.linspace(0, 1, max(2, int(np.hypot(a[0] - b[0], a[1] - b[1]) * 5))):
            X, Y = a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u; X = int(round(X)); Y = int(round(Y - (.25 if X % 2 == 0 else -.25))); q = (min(max(X, 0), S - 1), min(max(Y, 0), S - 1))
            if out and out[-1] != q and q not in nb(*out[-1]): out.append(min(nb(*out[-1]), key=lambda c: dist(c, q)))
            if not out or out[-1] != q: out.append(q)
    return out
xy = lambda s: [tuple(map(float, p.split())) for p in s.split('/')]
tree = cKDTree(np.c_[lon.ravel() * .8, lat.ravel()]); cell = lambda a, b: divmod(int(tree.query([a * .8, b])[1]), S)[::-1]
def parse(s, k): return [(' '.join(q[:i]), int(q[i]), int(q[i + 1]), k, ' '.join(q[i + 2:])) for l in s.strip().splitlines() for p in l.split('|') for q in [p.split()] for i in [next(i for i, v in enumerate(q) if v.isdigit())]]
city, gates, field, port0 = parse(CITY, 16), parse(GATE, 17), parse(FIELD, 15), parse(PORT, 18); ports = [(n, x, y, k, r.split(' ', 1)[1], int(r.split()[0])) for n, x, y, k, r in port0]
known = [c[0] for c in city]; assert len({p[0] for p in city + gates + field + port0}) == len(city + gates + field + port0), '같은 이름'
for *_, r in gates + field + [p[:5] for p in ports]: assert r in known, r
print('성', len(city), '관문', len(gates), '항구', len(ports), '격전지 마을', len(field), '| 17칸보다 가까운 성', [(a[0], b[0], dist(a[1:3], b[1:3])) for i, a in enumerate(city) for b in city[i + 1:] if dist(a[1:3], b[1:3]) < 17])

# ── 땅의 갈래: 음영의 흩어짐(험한 정도) ──
sr = np.asarray(Image.open(D / 'shadedrelief.jpg').convert('L'), np.float32); h, w = sr.shape
r, c = ((90 - lat) / 180 * h).astype(int), ((lon + 180) / 360 * w).astype(int); y0, y1, x0, x1 = r.min() - 12, r.max() + 12, c.min() - 12, c.max() + 12; sr = sr[y0:y1, x0:x1]
mu = nd.uniform_filter(sr, 7); rug = np.sqrt(np.maximum(nd.uniform_filter(sr * sr, 7) - mu * mu, 0))[r - y0, c - x0]
T = np.full((S, S), SEA, np.uint8); T[land] = FLAT; rl = rug / np.quantile(rug[land], .9) + N3 * .1 + N1 * .05
for q, t in ((.54, LOW), (.70, MID), (.87, HIGH)): T[land & (rl > np.quantile(rl[land], q))] = t
T[(T == FLAT) & (N3 > (.75 if True else 0)) & (yy > 40)] = WOOD; T[(T == FLAT) & (N3 > 1.2)] = WOOD
walls = np.zeros((S, S), bool)
for q in MARSHES: T[oval(*q, e=.3) & np.isin(T, (FLAT, WOOD, LOW))] = MARSH
def river(P):
    Q = [P[0]]
    for k, (a, b) in enumerate(zip(P, P[1:])):   # 물굽이
        L = np.hypot(b[0] - a[0], b[1] - a[1]) or 1
        for u in (.33, .67, 1.): e = np.sin(u * np.pi) * (1.6 if (k + int(u * 3)) % 2 else -1.6) * min(1, L / 12); Q.append((a[0] + (b[0] - a[0]) * u - (b[1] - a[1]) / L * e, a[1] + (b[1] - a[1]) * u + (b[0] - a[0]) / L * e))
    for x, y in path(Q):
        if land[y, x]: T[y, x] = RIVER
for s in RIVER_LL.values(): river([cell(*p) for p in xy(s)])
for s in RIVER_XY.values(): river(xy(s))
for n, (wd, s) in RIDGE.items():
    P = path(xy(s))
    for x, y in P: m = ((xx - x) * .866) ** 2 + (yy + half - y - (.5 if x % 2 == 0 else 0)) ** 2 < (wd + N3 * .7) ** 2; T[m & land & ~np.isin(T, (RIVER, CRAG))] = HIGH
    for x, y in P:
        m = ((xx - x) * .866) ** 2 + (yy + half - y - (.5 if x % 2 == 0 else 0)) ** 2 < (wd * .32 + N1 * .45) ** 2; T[m & land & (T == HIGH)] = CRAG
        if land[y, x]: T[y, x] = RAPID if T[y, x] == RIVER else CRAG; walls[y, x] = True
for x, y, a, b, t in ((124, 210, 3, 1.8, MID), (205, 119, 3, 2, MID)): T[oval(x, y, a, b) & land] = t   # 한라산 성인봉

# 성 둘레의 들. 달구벌은 성이 아니지만 산으로 둘러싸인 큰 분지다
for n, x, y, k, f in city + [p for p in field if p[0] == '달구벌']:
    m = (((xx - x) * .866) ** 2 + (yy + half - y) ** 2 < (6.5 + N3 * 1.2) ** 2) & land & np.isin(T, (MID, HIGH, CRAG)) & ~walls; T[m] = np.where(N3[m] > .7, WOOD, np.where(N3[m] > .2, LOW, FLAT))
    for b in range(y - 3, y + 4):
        for a in range(x - 3, x + 4):
            if 0 <= a < S and 0 <= b < S and dist((a, b), (x, y)) <= 1:
                if not land[b, a]: land[b, a] = True; T[b, a] = FLAT
                if T[b, a] not in (RIVER, FLAT) and not walls[b, a]: T[b, a] = FLAT
for n, x, y, k, f in field:
    x, y = min(((a, b) for b in range(y - 5, y + 6) for a in range(x - 5, x + 6) if 0 <= a < S and 0 <= b < S and land[b, a] and not walls[b, a]), key=lambda q: dist(q, (x, y)), default=(x, y))
    if T[y, x] in (HIGH, CRAG, CLIFF): T[y, x] = LOW

# ── 해안: 갇힌 물을 메우고 나루를 앉힌다 ──
seen = np.zeros((S, S), bool); st = [(100, 150), (205, 100), (170, 212)]
for x, y in st: assert not land[y, x]; seen[y, x] = True
while st:
    x, y = st.pop()
    for a, b in nb(x, y):
        if not seen[b, a] and not land[b, a]: seen[b, a] = True; st.append((a, b))
m = ~land & ~seen; land |= m; T[m] = MARSH
coast = [(x, y) for y in range(S) for x in range(S) if land[y, x] and any(seen[b, a] for a, b in nb(x, y))]; cs = set(coast); where, openc = {}, set()
for n, x, y, k, f, wide in ports:
    q = min((p for p in coast if p not in openc and not walls[p[1], p[0]]), key=lambda p: (dist(p, (x, y)), p)); where[n] = q; openc |= {q, *[v for v in nb(*q) if v in cs][:1 if wide == 1 else 4]}
    if dist(q, (x, y)) > 5: print('나루가 해안에서 멂', n, (x, y), q)
for x, y in coast:
    if (x, y) in openc: T[y, x] = RIVER if T[y, x] == RIVER else SAND
    elif T[y, x] in (MID, HIGH) or N1[y, x] > .9 and x > 60: T[y, x] = CLIFF if N3[y, x] > 0 else CRAG
for q in ((96, 134, 3, 1.6), (113, 140, 3, 2), (122, 172, 2.2, 5), (117, 184, 2, 4), (126, 145, 2, 3)): T[oval(*q) & land & (T == FLAT)] = MARSH   # 서해의 갯벌

# ── 나루에서 성까지, 관문, 큰길 ──
def walk(a, b, cost, stop=0):
    dd = {a: 0}; pr = {}; q = [(0, a)]
    while q:
        c, u = heapq.heappop(q)
        if dist(u, b) <= stop:
            out = [u]
            while u != a: u = pr[u]; out.append(u)
            return out
        if c > dd[u]: continue
        for v in nb(*u):
            w = cost(v)
            if w is not None and c + w < dd.get(v, 1e9): dd[v] = c + w; pr[v] = u; heapq.heappush(q, (c + w, v))
spot = {n: (x, y) for n, x, y, *_ in city}
for n, *_, f, wide in ports:
    if n in FAR: continue
    P = walk(where[n], spot[f], lambda v: None if not land[v[1], v[0]] or walls[v[1], v[0]] else {FLAT: 1, SAND: 1, WOOD: 1.6, MARSH: 1.6, LOW: 1.5, MID: 2.4, HIGH: 4, RIVER: 2}.get(int(T[v[1], v[0]]), 7), 1)
    if P is None: print('성까지 길을 못 냄', n, f, where[n]); continue
    for x, y in P:
        if T[y, x] in (HIGH, CRAG, CLIFF, RAPID): T[y, x] = LOW
TH = {}; TURN = {'추풍령': 0}   # 산줄기가 휘는 자리는 길의 방향(도)을 적어 준다
def carve(n, x, y):   # 벽에 폭 한 칸의 고개를 낸다
    g = min(((a, b) for b in range(y - 6, y + 7) for a in range(x - 6, x + 7) if 0 <= a < S and 0 <= b < S and walls[b, a] and T[b, a] != RAPID), key=lambda p: dist(p, (x, y)))
    c = sorted(((a, b) for b in range(g[1] - 7, g[1] + 8) for a in range(g[0] - 7, g[0] + 8) if 0 <= a < S and 0 <= b < S and 0 < T[b, a] <= 11), key=lambda p: dist(p, g)); a = c[0]
    if n in TURN: a = next(q for q in c if abs(np.sin(np.radians(np.degrees(np.arctan2(q[1] - g[1] - (.5 if q[0] & 1 else 0) + (.5 if g[0] & 1 else 0), (q[0] - g[0]) * .866)) - TURN[n]))) < .3)
    v = np.array([a[0] - g[0], a[1] - g[1]], float); b = next((q for q in c if np.dot(v, [q[0] - g[0], q[1] - g[1]]) < -.5 * np.hypot(*v) * np.hypot(q[0] - g[0], q[1] - g[1])), None)
    if b is None: raise SystemExit('관문 뒤에 땅이 없음 ' + n)
    for e in (a, b):
        for u in path([g, e]): T[u[1], u[0]] = PASS; walls[u[1], u[0]] = False
    e = np.degrees(np.arctan2((b[1] - (.5 if b[0] & 1 else 0)) - (a[1] - (.5 if a[0] & 1 else 0)), (b[0] - a[0]) * .866)) % 180; e = TURN.get(n, e); TH[g] = min((0, 30, 90, 150), key=lambda t: min(abs(t - e), 180 - abs(t - e))); return g
gates = [(n, *carve(n, x, y), k, f) for n, x, y, k, f in gates]; at = {n: (x, y) for n, x, y, *_ in city + gates}; nogo = {(x, y) for _, x, y, *_ in gates}
BEND = np.clip(1 + N3 * .35, .5, 2)   # 들길이 자로 그은 듯하지 않게
COST = {FLAT: 2, ROAD: 1, SAND: 2.4, MARSH: 5, WOOD: 4, LOW: 4, MID: 7, HIGH: 12, PASS: 2, FORD: 3, RIVER: 6}
for l in ROADS:
    v = l.split()
    for a, b in zip(v, v[1:]):
        P = walk(at[a], at[b], lambda v: None if v in nogo and v != at[b] or int(T[v[1], v[0]]) not in COST else COST[int(T[v[1], v[0]])] * (1 if T[v[1], v[0]] == ROAD else BEND[v[1], v[0]]))
        if P is None: print('길이 없음', a, b); continue
        for x, y in P: t = T[y, x]; T[y, x] = PASS if t in (MID, HIGH, LOW, PASS) else FORD if t in (RIVER, FORD) else ROAD
for n, x, y, *_ in gates: T[y, x] = PASS

# ── 거점과 자료 ──
places = [dict(n=n, x=int(x), y=int(y), k=k, f=f) for n, x, y, k, f in city] + [dict(n=n, x=int(x), y=int(y), k=k, f='', r=f, th=TH[x, y]) for n, x, y, k, f in gates] + [dict(n=n, x=int(where[n][0]), y=int(where[n][1]), k=18, f='', r=f) for n, *_, f, _ in ports]
for n, x, y, k, f in field:
    q = min(((a, b) for b in range(y - 6, y + 7) for a in range(x - 6, x + 7) if 0 <= a < S and 0 <= b < S and 0 < T[b, a] <= 9 and all(dist((a, b), (p['x'], p['y'])) > 3 for p in places)), key=lambda c: dist(c, (x, y)), default=None)
    if q is None: print('마을 자리가 없음', n); continue
    places.append(dict(n=n, x=int(q[0]), y=int(q[1]), k=15, f='', r=f))
b64 = lambda a: base64.b64encode(np.ascontiguousarray(a).tobytes()).decode()
high = np.zeros((S, S), np.uint8); high[land] = np.select([T[land] == t for t in (LOW, MID, HIGH, CRAG, CLIFF)], [30, 60, 100, 130, 30], 8)
def around():   # 시작 전 화면의 둘레(500x375칸, 1 물 2~15 땅): 지도 끝의 어긋남을 밖으로 갈수록 줄여 실제 땅으로 잇는다
    X, Y = np.meshgrid((np.arange(500) * 8 + 4 - 1634) * (S - 1) / 855, (np.arange(375) * 8 + 4 - 962) * (S - 1) / 1000)
    A = np.c_[xx.ravel(), (yy + half).ravel(), np.ones(N)]; cx, cy = np.clip(X, 0, S - 1), np.clip(Y, 0, S - 1); keep = np.exp(-(np.hypot(X - cx, Y - cy) / 75) ** 2); g = []
    for v in (lon, lat):
        f = np.linalg.lstsq(A, v.ravel(), rcond=None)[0]; off = nd.gaussian_filter(v - (A @ f).reshape(S, S), 3, mode='nearest'); g.append(f[0] * X + f[1] * Y + f[2] + keep * nd.map_coordinates(off, [cy, cx], order=1))
    mask = np.frombuffer(gzip.decompress((D / 'lsmask_5min_i.bin').read_bytes()), np.uint8).reshape(2160, 4320); r, c = np.clip(((g[1] + 90) * 12).astype(int), 0, 2159), ((g[0] + 180) * 12).astype(int) % 4320
    dry = mask[r, c] > 0; dry = nd.binary_opening(nd.binary_closing(np.pad(dry, 3, mode='edge'), iterations=1), iterations=1)[3:-3, 3:-3] | dry & (nd.uniform_filter(dry.astype(float), 3) > .5)
    lab, n = nd.label(dry, np.ones((3, 3)))   # 이 전장에 없는 일본 열도와, 지도 안에 이미 크게 그린 제주도가 밖에 또 나오지 않게
    for k, (v, u) in enumerate(nd.center_of_mass(dry, lab, range(1, n + 1)), 1):
        a, o = g[1][int(v), int(u)], g[0][int(v), int(u)]
        if (lab == k).sum() < 9000 and (129 < o < 156 and 24 < a < 46.5 or 125 < o < 128 and 32 < a < 34.5): dry[lab == k] = False
    sf = np.asarray(Image.open(D / 'shadedrelief.jpg').convert('L').resize((3600, 1800), Image.BILINEAR), np.float32); m = nd.uniform_filter(sf, 7); rough = nd.gaussian_filter(np.sqrt(np.maximum(nd.uniform_filter(sf * sf, 7) - m * m, 0)), 4)[np.clip(((90 - g[1]) * 10).astype(int), 0, 1799), ((g[0] + 180) * 10).astype(int) % 3600]
    out = np.where(dry, 2 + np.round(np.clip(rough / np.quantile(rough[dry], .97), 0, 1) * 8), 1).astype(np.uint8); inside = (X >= 0) & (X <= S - 1) & (Y >= 0) & (Y <= S - 1)
    u = np.clip(np.round(X).astype(int), 0, S - 1); v = np.clip(np.round(Y - half[0, u]).astype(int), 0, S - 1); sea = np.isin(T[v, u], (FORD, RIVER, SEA, RAPID)); out[inside] = np.where(sea, 1, np.maximum(out, 2))[inside]; return out
J = dict(around=b64(around()), W=S, H=S, X0=0, Y0=0, t=b64(T), rim=b64(np.zeros(N, np.uint8)), e=b64(high), wall=b64(walls.astype(np.uint8)), jp=b64(np.zeros(N // 8, np.uint8)), area=[None] * 344, city={}, new=[], gaz={}, hist=dict(samguk=[dict(p, s=2, c=p['y'] * S + p['x']) for p in places], line=[]))
np.save(OUT / 'T.npy', T); (OUT / 'samguk.json').write_text(json.dumps(J, ensure_ascii=False, separators=(',', ':')), encoding='utf-8'); print('거점', len(places))
if len(sys.argv) > 2: w = Path(sys.argv[2]); (w.parent / 'samguk.json').write_text(json.dumps(J, ensure_ascii=False, separators=(',', ':')), encoding='utf-8'); A = json.loads(w.read_text(encoding='utf-8')); A['sg'] = J; w.write_text(json.dumps(A, ensure_ascii=False, separators=(',', ':')), encoding='utf-8'); print('넣음', w)
