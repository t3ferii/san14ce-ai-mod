# -*- coding: utf-8 -*-
"""가상 확대전장 「고구려 중원정복」(goguryeo)의 땅(goguryeo1229). 중원은 삼국지14 원작의 땅을 줄여 옮기고, 요동·한반도·초원은 실제 지형으로 잇는다.
  uv run --no-project --with basemap-data --with numpy --with scipy --with pillow python -X utf8 tools/map_mock/goguryeo_land.py <작업 폴더>
<작업 폴더>/orig_t.npy = 원작 지형 220x220칸(world.json의 t에서 [190:410, 300:520]). 원작 자료라 저장소에 넣지 않는다. 결과 = <작업 폴더>/goguryeo.json(real_put.js가 world.json에 넣는다)과 goguryeo.png.
자리: 원작 칸 (x, y) -> 새 칸 ((x-60)*SX+4, (y-134)*SY+206). 한반도의 크기는 사용자가 확인한 것이라 KEY를 줄이지 않는다(2026-12-29 「그정도 크기 맘에 들어」)."""
import base64, gzip, json, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage as nd
from scipy.interpolate import RBFInterpolator
from scipy.spatial import cKDTree
import mpl_toolkits.basemap_data as bd
Image.MAX_IMAGE_PIXELS = None; OUT = Path(sys.argv[1]); D = Path(list(bd.__path__)[0]); S, N, R, SX, SY, ID = 220, 48400, .866, .82, .95, 'goguryeo'
FLAT, ROAD, SAND, MARSH, WOOD, LOW, MID, HIGH, PASS, FORD, RIVER, SEA, CRAG, CLIFF, RAPID = 1, 2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 14, 19, 20, 21
rng = np.random.default_rng(617); noise = lambda s: (lambda a: (a - a.mean()) / a.std())(nd.gaussian_filter(rng.standard_normal((S, S)), s)); N1, N3 = noise(1), noise(2.2)
BEND, SE = 185, .6   # 산동 반도의 끝은 조금 줄여 서해를 남긴다
new = lambda x, y: (np.where(np.asarray(x) > BEND, (BEND - 60) * SX + 4 + (np.asarray(x) - BEND) * SE, (np.asarray(x) - 60) * SX + 4), (np.asarray(y) - 134) * SY + 206)
KO = lambda a, b: (208 - (129.55 - a) * 14.1, 171 - (b - 34.3) * 15.3)   # 한반도: 실제 모양 그대로 한 비율로 크게(사용자 2026-12-29 「대한민국 지도하면 나오는 한반도 shape」)

# ── 표 ──  이름 경도 위도 [원작 칸] 세력
CITY = """평양성 125.75 39.05 고구려|국내성 126.2 41.15 고구려|요동성 123.2 41.27 고구려|신성 124.1 42.0 고구려|안시성 122.8 40.75 고구려|비사성 121.8 39.15 고구려|오골성 124.0 40.45 고구려|부여성 125.0 44.0 고구려|책성 129.8 42.8 고구려|한성 125.6 38.45 고구려|비열홀 127.45 39.1 고구려
사비 126.9 36.28 백제|완산 127.15 35.8 백제|발라 126.7 35.0 백제|금성 129.2 35.85 신라|북한산성 127.0 37.6 신라|국원 127.95 37.0 신라|하슬라 128.8 37.7 신라|대야성 128.15 35.5 신라
강도 119.43 32.4 193 101 수|산양 119.15 33.5 184 93 수|팽성 117.2 34.27 170 80 수|동래 119.95 37.18 207 42 수|낙양 112.45 34.65 99 74 동도|홍농 111.2 34.75 82 71 동도|장안 108.95 34.27 68 70 서도|하동 110.45 34.85 88 54 서도
태원 112.47 37.74 107 35 당|서하 111.78 37.27 88 38 당|형양 113.4 34.8 111 75 위|영천 113.85 34.02 119 99 위|동군 114.6 35.5 142 67 위|여남 114.35 33.0 133 117 위|낙수 116.0 38.15 151 31 하|평원 116.45 37.3 153 51 하
탁군 116.35 39.9 135 14 탁군|북평 118.85 39.9 168 18 탁군|유성 120.45 41.6 탁군|어양 117.4 40.05 153 9 고개도|마읍 112.43 39.33 104 18 유무주|안문 112.96 39.07 116 22 유무주|정양 111.9 40.5 유무주
노군 116.85 35.55 165 68 서원랑|낭야 118.35 35.05 184 70 서원랑|역양 118.35 31.72 171 113 두복위|관군 111.75 33.05 95 98 주찬
여양 114.55 35.65 130 58|위군 114.4 36.2 125 47|상당 113.1 36.2 108 50|역성 117.0 36.67 170 53|북해 118.48 36.7 188 50|양군 115.65 34.4 142 87|수춘 116.78 32.58 157 102|여강 117.28 31.85 158 112|단양 118.78 32.04 191 123|양양 112.15 32.02 98 134|탐라 126.52 33.5
돌궐 114.8 42.2|거란 119.5 43.3|속말 126.8 43.9"""
KEY = """116.4 39.9 66 92|115.4 40.4 57 82|112.9 39.2 49 99|113.3 40.1 44 80|113 42.5 38 45|116 41.6 70 56|118 43.5 85 28|119.8 40.0 104 88|118.95 39.4 98 97|120.8 40.75 112 79|120.45 41.6 108 58|121.8 41.4 121 60|123.2 41.27 138 60|123.4 42.4 138 38|122.1 40.6 126 74
121.2 38.8 124 101|122.0 39.2 130 95|123.2 39.7 136 89|124.35 40.05 142 84|125.2 44.3 156 11|126.2 41.1 166 65|128.1 42.0 189 54|129.8 42.9 208 38|130.65 42.3 214 48|129.8 41.6 207 62|129.7 41.0 205 70|129.2 40.65 199 76|128.2 40.0 189 83"""
FIX = {'탐라': (178, 189)}
K = np.array([[float(v) for v in t.split()] for t in KEY.replace('\n', '|').split('|')] + [(a, b, *KO(a, b)) for a in np.arange(124.5, 130.1, .7) for b in np.arange(33.9, 39.8, .7)]); SC = np.array([1, 1 / R]); geo = lambda q: np.c_[(q[:, 0] - 119) * .8, q[:, 1] - 38]
f = RBFInterpolator(geo(K[:, :2]), K[:, 2:] * SC, kernel='thin_plate_spline', smoothing=.05); fwd = lambda q: f(geo(np.atleast_2d(np.asarray(q, float)))) / SC
city = []
for t in CITY.replace('\n', '|').split('|'):
    v = t.split(); i = next((k for k, s in enumerate(v[1:], 1) if not s[0].isdigit()), len(v)); q = [float(s) for s in v[1:i]]
    city.append(dict(n=v[0], k=16, f=' '.join(v[i:]), ll=q[:2], o=q[2:] or None, at=np.array(FIX[v[0]] if v[0] in FIX else new(*q[2:]) if q[2:] else fwd([q[:2]])[0], float)))
xy0 = np.array([p['at'] for p in city]); xy = xy0.copy(); names_ = [p['n'] for p in city]; om = np.array([p['o'] is not None for p in city])
hexd = lambda d: np.maximum(np.abs(d[..., 0]), np.abs(d[..., 1]) + np.abs(d[..., 0]) / 2)   # 게임의 칸 거리
for it in range(6000):
    d = xy[:, None] - xy[None]; h = hexd(d); np.fill_diagonal(h, 99); lack = np.clip(18.2 - h, 0, None); e = np.hypot(d[..., 0], d[..., 1]) + 1e-6
    xy = xy + .15 * (d / e[..., None] * lack[..., None]).sum(1) + .002 * (xy0 - xy); xy = np.clip(xy, 11, 208)
    if lack.max() < .5 and it > 500: break
cellp = lambda v: (lambda x: (x, int(np.clip(round(v[1] + (0 if x % 2 else -.5) * 0), 0, S - 1))))(int(np.clip(round(v[0]), 0, S - 1)))
def nb(x, y): o = -1 if x & 1 else 0; return [(a, b) for a, b in ((x, y - 1), (x, y + 1), (x - 1, y + o), (x - 1, y + o + 1), (x + 1, y + o), (x + 1, y + o + 1)) if 0 <= a < S and 0 <= b < S]
def dist(a, b): r = lambda p: p[1] - ((p[0] + (p[0] & 1)) >> 1); p, q = a[0] - b[0], r(a) - r(b); return max(abs(p), abs(q), abs(p + q))
for p, v in zip(city, xy): p['c'] = cellp(v)
print('자리', it, '번 | 17칸보다 가까운 성', [(a['n'], b['n'], dist(a['c'], b['c'])) for i, a in enumerate(city) for b in city[:i] if dist(a['c'], b['c']) < 17]); mv = np.hypot(*((xy - xy0) * [R, 1]).T); print('민 칸', [(names_[i], round(float(mv[i]), 1)) for i in np.argsort(-mv)[:12]])

# ── 칸마다의 경위도: 한반도 쪽은 KEY, 중원은 성의 경위도로 ──
G = np.stack(np.meshgrid(np.arange(108, 134, .08), np.arange(31, 48, .08)), -1).reshape(-1, 2); W = fwd(G); yy, xx = np.mgrid[0:S, 0:S]; dd, ii = cKDTree(W * [R, 1]).query(np.c_[xx.ravel() * R, yy.ravel()], k=4); ww = 1 / (dd + .05) ** 2; ww /= ww.sum(1, keepdims=True); L2 = (G[ii] * ww[..., None]).sum(1).reshape(S, S, 2); lon, lat = L2[..., 0], L2[..., 1]
dv = xy - xy0; east = np.array([p['o'] is None and p['n'] not in FIX for p in city]); anc = np.array([p['ll'] for p in city]); g = np.r_[xy, [new(60, 20), new(60, 134), new(200, 134), (4, 40), (60, 4), (120, 4), (215, 60), (216, 175), (200, 90)]]; gl = np.r_[anc, [(108.5, 38.6), (108.6, 31.6), (120.2, 31.3), (110.5, 42.2), (115.5, 45.5), (121.5, 45.5), (130.3, 41.8), (130.0, 34.3), (128.7, 39.6)]]
ff = RBFInterpolator(g * [R, 1], gl, kernel='linear', smoothing=.3); GEO = ff(np.c_[xx.ravel() * R, yy.ravel()]).reshape(S, S, 2)

# ── 원작 땅과 실제 땅 ──
o = np.load(OUT / 'orig_t.npy'); push = RBFInterpolator(xy0[om] * [R, 1], dv[om], kernel='gaussian', epsilon=1 / 10, smoothing=.1); u = push(np.c_[xx.ravel() * R, yy.ravel()]).reshape(S, S, 2)
xw = xx - u[..., 0]; ix, iy = np.round(np.where(xw > (BEND - 60) * SX + 4, BEND + (xw - (BEND - 60) * SX - 4) / SE, (xw - 4) / SX + 60)).astype(int), np.round((yy - 206) / SY + 134 - u[..., 1] / SY).astype(int); ok = (ix >= 0) & (ix < 220) & (iy >= 0) & (iy < 220); T0 = np.where(ok, o[iy.clip(0, 219), ix.clip(0, 219)], 23)
zone = (yy > 85) & (xx < 101) | (yy > 109) & (xx < 134); raw = (D / 'gshhs_i.dat').read_bytes(); im = Image.new('L', (4000, 2400)); dr = ImageDraw.Draw(im)
for l in (D / 'gshhsmeta_i.dat').read_text().splitlines():
    t = l.split(); a = float(t[1])
    if int(t[0]) != 1 or a < 250: continue
    p = np.frombuffer(raw[int(t[5]):int(t[5]) + int(t[6])], '<f4').reshape(-1, 2)
    if a < 700 and not (125 < p[:, 0].mean() < 129.2 and 34 < p[:, 1].mean() < 38.2): continue
    if a < 700: p = p.mean(0) + (p - p.mean(0)) * 1.25   # 강화·진도·남해·거제는 조금 키운다
    if p[:, 0].max() < 100 or p[:, 0].min() > 140 or p[:, 1].max() < 26 or p[:, 1].min() > 50 or 126 < p[:, 0].mean() < 127 and p[:, 1].mean() < 33.8: continue
    dr.polygon([((x - 100) * 100, (50 - y) * 100) for x, y in p.astype(float)], fill=255)   # 한반도의 섬은 아래에서 한다
M = np.asarray(im) > 0; land = M[((50 - lat) * 100).astype(int).clip(0, 2399), ((lon - 100) * 100).astype(int).clip(0, 3999)] & ((yy < 109) | (xx > 138)) & ((lon < 119.2) | (lat > 38.5) | (lon > 124)) & ~((lon > 129.0) & (lat < 34.9)) & ~((lon > 131.3) & (lat < 42.3))
if __name__ == '__main__' and len(sys.argv) > 2 and sys.argv[2] == '--pos':
    for p in city: print(p['n'], *p['c'], end=' | ')
    im = Image.new('RGB', (S * 6, S * 7)); a = np.where(zone, T0, np.where(land, 1, 14)); pal = np.full((256, 3), 90, np.uint8); pal[1:6] = (170, 184, 120); pal[8] = (150, 140, 90); pal[9] = (130, 110, 80); pal[10] = (100, 85, 70); pal[19] = (40, 30, 30); pal[13] = pal[12] = (120, 180, 230); pal[14] = pal[24] = (60, 100, 160); pal[20] = (90, 40, 40); pal[21] = (30, 60, 110); pal[11] = (200, 120, 60)
    im = Image.fromarray(pal[a]).resize((S * 6, S * 7), 0); d_ = ImageDraw.Draw(im); ft = ImageFont.truetype('malgunbd.ttf', 17)
    for k in range(0, 220, 20): d_.line([(k * 6, 0), (k * 6, 1540)], fill=(255, 255, 255)); d_.line([(0, k * 7), (1320, k * 7)], fill=(255, 255, 255)); d_.text((k * 6 + 2, 2), str(k), font=ft, fill=(255, 255, 0)); d_.text((2, k * 7 + 2), str(k), font=ft, fill=(255, 255, 0))
    for p in city: x, y = p['c'][0] * 6 + 3, p['c'][1] * 7 + 3; d_.rectangle((x - 5, y - 5, x + 5, y + 5), fill=(255, 0, 0)); d_.text((x, y - 14), p['n'], font=ft, fill=(255, 255, 255), anchor='mm', stroke_width=2, stroke_fill=(0, 0, 0))
    im.save(OUT / 'pos.png'); sys.exit()

# ── 표 2: 자리는 칸 ──
RIDGE = {   # 이어진 험산. 관문 말고는 넘지 못한다. 이름: [폭, 칸의 줄]
 '음산': [2.6, '0 60/16 55/34 42/47 27/62 16/80 9/92 0'], '백산': [2.4, '192 0/198 11/208 18/219 22'], '연산': [2.3, '61 82/65 77/75 74/87 75/97 80/106 88'], '태행': [2.3, '61 82/61 92/60 100/55 108/50 116/49 124/50 130/48 138'],
 '숭산': [2.0, '53 138/52 146/52 153/47 158/37 160/27 159/22 161/12 163/0 164'], '효산': [2.0, '20 146/15 149/9 154/6 163'], '천산': [2.4, '152 54/145 62/141 70/138 79/134 88/131 91'],
 '소백': [2.0, '200 126/195 134/190 141/185 147/182 153/182 160/183 170'], '낭림': [2.2, '183 50/179 62/177 74/175 86/176 96']}
GATE = '거용관 65 77 탁군|노룡새 87 75 어양|임유관 101 84 북평|정형관 54 109 태원|호관 50 126 상당|호뢰관 52 148 형양|이궐관 37 160 낙양|동관 15 149 장안|마천령 142 67 요동성|죽령 195 134 국원|추풍령 188 144 금성|팔량치 182 156 대야성'
TURN = {'임유관': 30, '노룡새': 90, '호뢰관': 0, '이궐관': 90, '정형관': 0, '호관': 0, '팔량치': 0}
PORT = """맹진 36 140 낙양|하양 42 136 상당|풍릉도 22 142 하동|백마진 72 139 동군|여양진 66 137 여양|낙구 88 127 역성|고당진 84 124 평원|발해구 92 104 낙수|과주 115 184 강도|경구 112 190 단양|횡강 100 189 역양|번구 36 196 관군|양양나루 33 199 양양|유수구 88 191 역양
봉래 119 113 동래|낭야대 113 148 낭야|갈석 102 92 북평|망해진 113 74 유성|요하구 125 72 안시성|도리진 125 101 비사성|박작구 141 85 오골성|패수진 153 101 평양성|장구진 148 112 한성|당항진 171 125 북한산성|기벌포 170 143 사비|죽막동 168 151 완산|회진 163 173 발라
가락포 198 158 대야성|율포 206 148 금성|안인진 197 117 하슬라|덕원포 180 95 비열홀|산지포 178 185 탐라|우산국 209 116 하슬라|독도 214 120 금성|상군 196 167 대야성"""
SITE = '''회락창 43 144 낙양|금용성 31 145 낙양|석자하 44 153 낙양|낙구창 48 142 형양|곽읍 27 120 하동|용문 19 123 하동|분음 19 134 하동|가호보 31 114 태원|영풍창 18 144 장안|경양 7 131 장안|여양창 64 132 여양|칠리정 72 101 낙수|임삭궁 71 91 탁군|여라성 117 64 유성|통정진 129 54 요동성|백암성 144 65 요동성|마수산 134 64 요동성|요택 124 64 안시성
살수 158 82 평양성|아단성 177 123 북한산성|황산벌 172 141 사비|아막성 187 153 대야성|가잠성 183 140 국원|금관 199 153 대야성'''   # 사건의 싸움터와 곡식 창고(마을로 선다)
LANDS = ((178, 189, 10, 5.5), (118, 118, 7, 5), (24, 113, 4, 5), (130, 95, 4, 4), (209, 113, 2.6, 2.4), (214, 120, 1.2, 1.2))   # 거점이 설 만큼 넓힌 땅. 탐라, 동래, 서하, 비사성, 울릉도, 독도
MARSHES = ((126, 62, 5, 8), (121, 68, 4, 4), (73, 150, 4, 4), (87, 118, 4, 4), (104, 172, 4, 4), (92, 142, 3, 4))   # 요택, 거야택, 두자항, 회수 어귀
FLATS = ((57, 121, 5, 6), (30, 113, 4, 4), (59, 152, 5, 5), (68, 188, 6, 4), (39, 126, 5, 6), (44, 120, 4, 4), (58, 100, 0.1, 0.1), (57, 172, 6, 5), (12, 134, 8, 5), (16, 157, 4, 3), (35, 92, 7, 6), (167, 65, 5, 5), (149, 78, 5, 5))
RIVER_LL = {'요하': [2, '123.6 43.4/123.0 42.3/122.7 41.75/122.45 41.28/122.15 40.8'], '압록강': [2, '128 41.5/126.9 41.72/126.4 40.98/125.6 40.75/124.95 40.45/124.35 40.0'], '대동강': [1, '126.6 39.7/126.4 39.35/125.8 39.0/125.3 38.75'], '청천강': [1, '126.6 40.3/126.0 39.95/125.55 39.65'],
 '한강': [1, '128.2 37.1/127.5 37.4/126.9 37.52/126.55 37.72'], '금강': [1, '127.6 36.5/127.1 36.5/126.8 36.1'], '낙동강': [1, '128.6 36.6/128.3 35.9/128.6 35.35/128.9 35.15'], '두만강': [1, '128.9 42.05/129.7 42.45/129.9 42.95/130.4 42.6'], '대릉하': [1, '119.8 41.5/120.6 41.7/121.2 41.4/121.3 40.95'], '혼하': [1, '125.0 42.1/124.2 41.95/123.4 41.7/122.7 41.4']}
RIVER_XY = {'하투': [2, '0 90/10 84/17 88/20 97/20 108'], '난하': [1, '88 62/91 70/92 82/97 92/101 99']}
OWN = {}

T = np.where(T0 == 23, SEA, T0).astype(np.uint8); T[np.isin(T0, (15, 16, 17, 18, 6, 7, 25))] = FLAT; T[T0 == 22] = CRAG; T[T0 == 24] = SEA; T[T0 == 21] = SEA; west = zone & (T0 != 23)
wl = west & ~np.isin(T, (SEA, RIVER, FORD)); land = np.where(west, ~np.isin(T, (SEA,)), land); half = np.where(xx % 2 == 0, .5, 0.); Y = yy + half
def oval(x, y, rx, ry, e=.16): return ((xx - x) / rx) ** 2 + ((Y - y) / ry) ** 2 < 1 + N3 * e
for q in LANDS: land |= oval(*q)
ISLE = np.zeros((S, S), bool)
for a, b, rx, ry in ((126.3, 37.68, 1.6, 2.2), (126.05, 34.32, 2.4, 1.9), (126.75, 34.0, 1.6, 1.3), (127.9, 34.5, 2.2, 1.9), (128.7, 34.62, 2.4, 2.9), (124.7, 37.85, 1.4, 1.2)):   # 강화·진도·완도·남해·거제·백령. 뭍과 한 칸 떨어진 섬으로 보이게 둘레를 물로 판다
    x, y = (float(v) for v in fwd([(a, b)])[0]); land &= ~(oval(x, y, rx + 1.2, ry + 1.2, 0)); ISLE |= oval(x, y, rx, ry, 0); land |= ISLE
sr = np.asarray(Image.open(D / 'shadedrelief.jpg').convert('L'), np.float32); h, w = sr.shape; r, c = ((90 - lat) / 180 * h).astype(int).clip(12, h - 13), ((lon + 180) / 360 * w).astype(int).clip(12, w - 13)
mu = nd.uniform_filter(sr, 7); rug = np.sqrt(np.maximum(nd.uniform_filter(sr * sr, 7) - mu * mu, 0))[r, c]; real = land & ~west; rl = rug / np.quantile(rug[real], .9) + N3 * .1 + N1 * .05; T[~west] = SEA; T[real] = FLAT; T[land & np.isin(T, (SEA,))] = FLAT
for q, t in ((.50, LOW), (.69, MID), (.87, HIGH)): T[real & (rl > np.quantile(rl[real], q))] = t
T[real & (T == FLAT) & (N3 > .85)] = WOOD; T[real & (yy < 70) & (T == FLAT) & (N3 < .3 - np.clip((xx - 96) / 22, 0, 9))] = SAND; walls = np.zeros((S, S), bool)
for q in FLATS: T[oval(*q, e=.3) & land & np.isin(T, (LOW, MID, HIGH, CRAG, CLIFF))] = FLAT
for q in MARSHES: T[oval(*q, e=.3) & land & np.isin(T, (FLAT, WOOD, LOW, SAND))] = MARSH
def path(P):
    out = []
    for a, b in zip(P, P[1:]):
        for u in np.linspace(0, 1, max(2, int(np.hypot(a[0] - b[0], a[1] - b[1]) * 5))):
            X, Z = a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u; X = int(round(X)); Z = int(round(Z - (.25 if X % 2 == 0 else -.25))); q = (min(max(X, 0), S - 1), min(max(Z, 0), S - 1))
            if out and out[-1] != q and q not in nb(*out[-1]): out.append(min(nb(*out[-1]), key=lambda c: dist(c, q)))
            if not out or out[-1] != q: out.append(q)
    return out
line = lambda s: [tuple(map(float, p.split())) for p in s.split('/')]
def river(P, w):
    Q = [P[0]]
    for k, (a, b) in enumerate(zip(P, P[1:])):
        L = np.hypot(b[0] - a[0], b[1] - a[1]) or 1
        for u in (.33, .67, 1.): e = np.sin(u * np.pi) * (1.4 if (k + int(u * 3)) % 2 else -1.4) * min(1, L / 12); Q.append((a[0] + (b[0] - a[0]) * u - (b[1] - a[1]) / L * e, a[1] + (b[1] - a[1]) * u + (b[0] - a[0]) / L * e))
    for x, y in path(Q):
        for a, b in [(x, y)] + ([(x + 1, y)] if w > 1 else []):
            if a < S and land[b, a]: T[b, a] = RIVER
for w_, s in RIVER_LL.values(): river([tuple(v) for v in fwd(line(s))], w_)
for w_, s in RIVER_XY.values(): river(line(s), w_)
for n, (wd, s) in RIDGE.items():
    P = path(line(s))
    for x, y in P: m = ((xx - x) * R) ** 2 + (Y - y - (.5 if x % 2 == 0 else 0)) ** 2 < (wd + N3 * .7) ** 2; T[m & land & ~np.isin(T, (RIVER, CRAG))] = HIGH
    for x, y in P:
        if land[y, x]: T[y, x] = RAPID if T[y, x] == RIVER else CRAG; walls[y, x] = True
for p in city:
    x, y = p['c']; m = (((xx - x) * R) ** 2 + (Y - y) ** 2 < (5.5 + N3) ** 2) & land & np.isin(T, (MID, HIGH, CRAG, CLIFF)) & ~walls; T[m] = np.where(N3[m] > .7, WOOD, np.where(N3[m] > .2, LOW, FLAT))
    for a, b in {v for q in [p['c']] + nb(x, y) for v in [q] + nb(*q)}:
        if dist((a, b), (x, y)) < 2 or T[b, a] == SEA: land[b, a] = True; walls[b, a] = False; T[b, a] = FLAT
# 물가와 나루
lab, n = nd.label(~land, np.ones((3, 3))); size = nd.sum(~land, lab, range(1, n + 1)); keep = np.isin(lab, [k for k in range(1, n + 1) if size[k - 1] >= 60]); m = ~land & ~keep; land |= m; T[m] = MARSH
coast = [(x, y) for y in range(S) for x in range(S) if land[y, x] and any(keep[b, a] for a, b in nb(x, y))]; cs, openc, ports = set(coast), set(), []
for t in PORT.replace('\n', '|').split('|'):
    n, a, b, own = t.split(); v = (int(a), int(b)); q = min((q for q in coast if q not in openc and not walls[q[1], q[0]] and 5 <= min(q[0], q[1], S - 1 - q[0], S - 1 - q[1]) and all(dist(q, u['c']) > 4 for u in city)), key=lambda q: (dist(q, v), q)); ports.append(dict(n=n, c=q, k=18, r=own)); openc |= {q, *[u for u in nb(*q) if u in cs][:2]}
    if dist(q, v) > 5: print('나루가 물가에서 멂', n, v, q)
for x, y in coast:
    if (x, y) in openc: T[y, x] = RIVER if T[y, x] == RIVER else SAND
    elif T[y, x] in (MID, HIGH): T[y, x] = CLIFF if N3[y, x] > .6 else LOW
    elif T[y, x] == CLIFF and N3[y, x] < .3: T[y, x] = LOW
    elif T[y, x] == FLAT and N1[y, x] > .4: T[y, x] = SAND
T[ISLE & np.isin(T, (CLIFF, HIGH, MID, MARSH, CRAG))] = LOW; walls[ISLE] = False
# 관문: 벽에 폭 한 칸의 고개를 낸다
gates = []; box = lambda x, y, r: [(a, b) for b in range(max(0, y - r), min(S, y + r + 1)) for a in range(max(0, x - r), min(S, x + r + 1))]; ctr = lambda c: np.array([c[0] * R, c[1] + (.5 if c[0] % 2 == 0 else 0)]); cel = lambda v: (lambda x: (x, int(np.clip(round(v[1] - (.5 if x % 2 == 0 else 0)), 0, S - 1))))(int(np.clip(round(v[0] / R), 0, S - 1)))
for t in GATE.split('|'):
    n, x, y, own = t.split(); x, y = int(x), int(y); g = min((q for q in box(x, y, 7) if walls[q[1], q[0]] and T[q[1], q[0]] != RAPID), key=lambda q: dist(q, (x, y))); W_ = np.array([ctr(q) for q in box(*g, 6) if walls[q[1], q[0]]]); W_ = W_ - W_.mean(0); d = np.linalg.eigh(W_.T @ W_)[1][:, 0]
    e = TURN.get(n, np.degrees(np.arctan2(d[1], d[0])) % 180); th = min((0, 30, 90, 150), key=lambda t: min(abs(t - e), 180 - abs(t - e))); d = np.array([np.cos(np.radians(th)), np.sin(np.radians(th))]); v = ctr(g)
    for s in (-1, 1):
        a = v + d * s * 4.6; Q = []
        for u in np.linspace(0, 1, 40):
            q = cel(v * (1 - u) + a * u)
            if not Q or Q[-1] != q: Q.append(q)
        for q in Q: T[q[1], q[0]] = T[q[1], q[0]] if T[q[1], q[0]] == SEA else PASS; walls[q[1], q[0]] = False
    T[g[1], g[0]] = PASS; gates.append(dict(n=n, c=g, k=17, r=own, th=int(th)))
sites = []
for t in SITE.replace('\n', '|').split('|'):
    n, a, b, own = t.split(); v = (int(a), int(b)); q = min((q for q in box(*v, 8) if land[q[1], q[0]] and not walls[q[1], q[0]] and T[q[1], q[0]] not in (CRAG, CLIFF, RIVER, SEA, RAPID, PASS) and all(dist(q, u['c']) >= (5 if u['k'] == 16 else 4) for u in city + gates + ports + sites)), key=lambda q: (dist(q, v), q)); sites.append(dict(n=n, c=q, k=15, r=own)); T[q[1], q[0]] = FLAT
    if dist(q, v) > 3: print('싸움터가 멂', n, v, q)
# 자료
places = [dict(n=p['n'], x=p['c'][0], y=p['c'][1], k=p['k'], s=2, f=p.get('f', ''), o=0, r=p.get('r', ''), c=p['c'][1] * S + p['c'][0], **({'th': p['th']} if 'th' in p else {})) for p in city + gates + ports + sites]
ex, ey = np.where(west, ix, np.clip(195 + (xx - 140) * .3, 180, 214)).clip(0, 219).astype(int), np.where(west, iy, np.clip(yy * .12, 0, 22)).clip(0, 219).astype(int); src = ey * S + ex
tree = cKDTree(GEO.reshape(-1, 2) * [.82, 1]); names = []; ks = ('goguryeo', 'han', 'hanv', 'liao', 'samguk'); L = [l.split(':', 1) for l in (Path(__file__).parent / 'gazetteer.txt').read_text(encoding='utf-8').splitlines() if ':' in l and l[0] != '#']
for l in sorted((l for l in L if l[0] in ks), key=lambda l: ks.index(l[0])):
    for v in l[1].split('/'):
        v = v.split(); a, b = float(v[-2]), float(v[-1]); e, i = tree.query([a * .82, b]); x, y = int(i % S), int(i // S)
        if '!' not in v[0] and e < .12 and 3 < x < 216 and 3 < y < 216 and land[y, x]: names.append([' '.join(v[:-2]), y * S + x])
b64 = lambda a: base64.b64encode(np.ascontiguousarray(a).tobytes()).decode(); high = np.zeros((S, S), np.uint8); high[land] = np.select([T[land] == t for t in (LOW, MID, HIGH, CRAG, CLIFF)], [30, 60, 100, 130, 30], 8)
def around():   # 시작 전 화면의 둘레(500x375칸, 1 물 2~10 땅)
    U, V = np.meshgrid((np.arange(500) * 8 + 4 - 1634) * (S - 1) / 855, (np.arange(375) * 8 + 4 - 962) * (S - 1) / 1000); A = np.c_[xx.ravel(), Y.ravel(), np.ones(N)]; cx, cy = np.clip(U, 0, S - 1), np.clip(V, 0, S - 1); k_ = np.exp(-(np.hypot(U - cx, V - cy) / 75) ** 2); g = []
    for v in (GEO[..., 0], GEO[..., 1]): q = np.linalg.lstsq(A, v.ravel(), rcond=None)[0]; off = nd.gaussian_filter(v - (A @ q).reshape(S, S), 3, mode='nearest'); g.append(q[0] * U + q[1] * V + q[2] + k_ * nd.map_coordinates(off, [cy, cx], order=1))
    mask = np.frombuffer(gzip.decompress((D / 'lsmask_5min_i.bin').read_bytes()), np.uint8).reshape(2160, 4320); r, c = np.clip(((g[1] + 90) * 12).astype(int), 0, 2159), ((g[0] + 180) * 12).astype(int) % 4320; dry = mask[r, c] > 0; dry = nd.binary_opening(nd.binary_closing(np.pad(dry, 3, mode='edge'), iterations=1), iterations=1)[3:-3, 3:-3]; lab, n = nd.label(dry, np.ones((3, 3)))
    for k, (v, u) in enumerate(nd.center_of_mass(dry, lab, range(1, n + 1)), 1):   # 이 전장에 없는 일본 열도와, 안에 이미 크게 그린 탐라가 밖에 또 나오지 않게
        a, o_ = g[1][int(v), int(u)], g[0][int(v), int(u)]
        if (lab == k).sum() < 9000 and (128.5 < o_ < 156 and 24 < a < 46.5 or 125 < o_ < 128 and 32 < a < 34.5): dry[lab == k] = False
    sf = np.asarray(Image.open(D / 'shadedrelief.jpg').convert('L').resize((3600, 1800), Image.BILINEAR), np.float32); m = nd.uniform_filter(sf, 7); rough = nd.gaussian_filter(np.sqrt(np.maximum(nd.uniform_filter(sf * sf, 7) - m * m, 0)), 4)[np.clip(((90 - g[1]) * 10).astype(int), 0, 1799), ((g[0] + 180) * 10).astype(int) % 3600]
    big = np.zeros((375, 500), bool); zz, zx = np.mgrid[0:375, 0:500]   # 황하·위수·장강은 지도 서쪽 밖으로도 이어진다(둘레 그림의 칸)
    for w, s in ((1.5, '213.5 191/213.6 178/212.5 171/208 168.5/204 170.5/198 168/190 173/184 183/175 187/168 196/157 198/148 206/136 208'), (1.0, '214 196/206 194/196 195/186 193/176 197'), (1.7, '212.5 230/208 223/203 219.5/198 221/190 229/181 230/172 238/161 237/152 247/146 259/138 266')):
        q = np.array([list(map(float, v.split())) for v in s.split('/')]); t = np.linspace(0, len(q) - 1, len(q) * 40); q = np.c_[[nd.gaussian_filter1d(np.interp(t, np.arange(len(q)), q[:, i]), 9, mode='nearest') for i in (0, 1)]].T
        for a, b in q: big |= np.hypot(zx - a, zz - b) <= w
    o_ = np.where(dry, 2 + np.round(np.clip(rough / np.quantile(rough[dry], .97), 0, 1) * 8), 1).astype(np.uint8); ins = (U >= 0) & (U <= S - 1) & (V >= 0) & (V <= S - 1); u = np.clip(np.round(U).astype(int), 0, S - 1); v = np.clip(np.round(V - half[0, u]).astype(int), 0, S - 1); o_[ins] = np.where(np.isin(T[v, u], (FORD, RIVER, SEA, RAPID)), 1, np.maximum(o_, 2))[ins]; o_[big] = 1; return o_
AR = around(); J = dict(around=b64(AR), W=S, H=S, X0=0, Y0=0, t=b64(T), rim=b64(np.zeros(N, np.uint8)), e=b64(high), wall=b64(walls.astype(np.uint8)), jp=b64(np.zeros(N // 8, np.uint8)), area=[None] * 344, city={}, new=[], gaz={}, src=b64(src.astype('<u2')), names=names, off=[], hist={ID: places, 'line': []})
(OUT / f'{ID}.json').write_text(json.dumps(J, ensure_ascii=False, separators=(',', ':')), encoding='utf-8'); print('성', len(city), '관문', len(gates), '나루', len(ports), '| 뭍', int(land.sum()), '넓은 물', int((T == SEA).sum()), '| 옛 고을 이름', len(names))
COL = np.zeros((25, 3), np.uint8); COL[1:22] = [(170, 184, 120), (205, 190, 140), (216, 198, 146), (128, 160, 112), (88, 124, 70), (60, 104, 66), (96, 90, 110), (150, 150, 100), (128, 120, 84), (108, 98, 74), (240, 200, 90), (130, 170, 190), (90, 140, 180), (84, 132, 170), (0, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0), (76, 60, 56), (60, 40, 50), (70, 120, 170)]
im = Image.fromarray(np.repeat(np.repeat(COL[T], 7, 0), 6, 1)); dr = ImageDraw.Draw(im); ft = ImageFont.truetype('malgunbd.ttf', 15)
for p in places: x, y = p['x'] * 6 + 3, p['y'] * 7 + (4 if p['x'] % 2 else 7); dr.ellipse((x - 5, y - 5, x + 5, y + 5), fill={16: (230, 40, 40), 17: (255, 150, 0), 18: (30, 60, 220), 15: (250, 250, 120)}[p['k']]); dr.text((x + 6, y - 10), p['n'], fill=(255, 255, 255), font=ft, stroke_width=2, stroke_fill=(0, 0, 0))
im.save(OUT / f'{ID}.png'); Image.fromarray((AR * 25).astype(np.uint8)).save(OUT / 'around.png')
