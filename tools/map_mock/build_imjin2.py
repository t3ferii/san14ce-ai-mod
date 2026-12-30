# -*- coding: utf-8 -*-
"""임진왜란 프리셋 2의 220x220칸 땅(imjin1226). 실제 해안선(GSHHS)을 부드러운 한 장의 변형으로 옮긴다. 게임 파일은 읽지 않는다.

  uv run --no-project --with basemap-data --with numpy --with scipy --with pillow python -X utf8 tools/map_mock/build_imjin2.py <출력 폴더>

KEY = 경위도 -> 지도 칸(가로, 세로). 화면에서 칸의 가로는 세로의 0.866배다(702 : 810.6). 그림도 이 비율로 그린다."""
import json, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage as nd
from scipy.interpolate import RBFInterpolator
from scipy.spatial import cKDTree
import mpl_toolkits.basemap_data as bd
Image.MAX_IMAGE_PIXELS = None
OUT = Path(sys.argv[1]); OUT.mkdir(parents=True, exist_ok=True)
D = Path(list(bd.__path__)[0]); S, F = 220, 6   # F = 칸 하나를 나누는 눈금
RATIO = 702 / 810.6

# ── 1. 자리 맞춤: 경도 위도 가로 세로 이름 ──
KEY = """
129.80 42.85 152 2 종성
130.65 42.30 166 9 두만강 어귀
129.70 41.55 154 21 경성
129.75 40.90 154 31 무수단
129.20 40.65 145 34 길주 남쪽
128.20 40.02 127 42 북청
127.60 39.78 116 46 함흥
127.45 39.20 113 55 원산
128.10 38.75 125 64 통천
128.60 38.20 137 73 속초
128.95 37.75 146 81 강릉
129.35 37.10 156 92 울진
129.42 36.50 161 105 영해
129.57 36.08 168 115 호미곶
129.45 35.60 166 138 울산
129.10 35.10 159 152 부산
128.60 35.05 146 158 웅천
128.42 34.82 138 172 통영
128.05 34.93 126 165 사천
127.75 34.62 108 187 여수
127.28 34.45 94 189 고흥
126.90 34.42 83 188 완도 앞
126.52 34.30 71 192 땅끝
126.30 34.75 60 172 목포
126.40 35.40 60 145 영광
126.55 35.95 65 122 군산
126.45 36.40 62 109 보령
126.13 36.80 52 99 태안
126.80 36.95 73 95 아산만
126.60 37.45 74 86 인천
126.60 37.80 74 80 임진강 어귀
125.70 37.95 57 76 해주
124.70 38.12 38 72 장산곶
125.10 38.70 47 61 진남포
125.40 39.45 53 51 안주 앞
124.60 39.65 41 48 철산
124.35 40.00 35 43 압록강 어귀
125.75 39.03 60 57 평양
127.00 37.55 94 82 한성
128.10 42.00 122 15 백두산
126.60 41.00 92 30 강계
127.90 37.00 107 94 충주
128.60 35.87 141 121 대구
127.15 35.82 84 133 전주
123.20 39.70 25 46 장하
121.70 39.05 12 53 금주
121.25 38.75 7 60 여순
122.10 40.60 17 31 영구
123.20 41.27 32 20 요양
121.80 41.60 11 14 광녕
121.00 40.85 4 25 금주만
124.90 41.70 60 16 허투알라
122.60 37.40 34 94 성산각
122.40 36.90 32 104 석도
120.75 37.82 18 88 등주
119.90 37.20 11 96 내주
120.35 36.10 20 118 교주만
119.30 35.10 17 141 해주만
120.60 33.50 25 168 강소
121.90 31.70 28 208 장강 어귀
127.78 34.95 115 167 광양만
127.50 34.83 102 174 순천만
127.12 34.62 88 183 보성만
127.40 35.41 104 146 남원
126.90 35.16 87 156 광주
128.08 35.19 125 152 진주
"""
JKEY = """
129.87 33.53 182 210 나고야성
129.55 33.35 176 214 히라도
130.40 33.62 190 202 하카타
130.95 33.95 193 195 시모노세키
131.10 33.60 199 202 부젠
131.70 33.55 206 202 구니사키
131.90 33.25 210 207 사가노세키
130.60 32.75 198 217 구마모토
129.80 32.70 184 220 나가사키
130.90 34.42 183 188 나가토
131.40 34.45 183 181 하기
132.60 35.42 185 164 이즈모
133.30 35.55 190 156 마쓰에
134.20 35.55 197 151 돗토리
135.25 35.77 204 142 단고
136.10 35.75 213 138 쓰루가
135.77 35.00 212 160 교토
135.45 34.68 212 173 오사카
134.70 34.75 207 174 히메지
133.95 34.55 204 180 오카야마
132.45 34.33 198 187 히로시마
131.80 33.95 197 194 도쿠야마
132.75 33.85 206 195 마쓰야마
134.05 34.35 209 184 다카마쓰
133.50 33.50 215 198 고치
"""
def table(s): a = [l.split() for l in s.strip().splitlines()]; return np.array([[float(v) for v in r[:4]] for r in a])
def tps(P, Q, sm): return RBFInterpolator(P, Q, kernel='thin_plate_spline', smoothing=sm)
K, J = table(KEY), table(JKEY)
SC = np.array([1, 1 / RATIO])   # 가로를 세로와 같은 자로
geo = lambda ll: np.c_[(ll[:, 0] - 127) * .8, ll[:, 1] - 37]
ungeo = lambda q: np.c_[q[:, 0] / .8 + 127, q[:, 1] + 37]
inv = {n: tps(k[:, 2:] * SC, geo(k[:, :2]), 1.5) for n, k in (('K', K), ('J', J))}
gx, gy = np.meshgrid((np.arange(S * F) + .5) / F - .5, (np.arange(S * F) + .5) / F - .5)   # 눈금마다의 칸 좌표
cs = np.c_[gx.ravel(), gy.ravel()]
LL = {n: ungeo(f(cs * SC)).reshape(S * F, S * F, 2) for n, f in inv.items()}
# 일본 쪽의 창: 이 선의 오른쪽은 일본 변형으로 본다
SEAM = np.array([[196, -5], [190, 100], [178, 140], [168, 166], [164, 190], [162, 225]], float)
jp = gx > np.interp(gy, SEAM[:, 1], SEAM[:, 0])
lonlat = np.where(jp[..., None], LL['J'], LL['K'])

# ── 2. 뭍과 바다 ──
def shapes(name):
    raw = (D / (name + '_i.dat')).read_bytes()
    for l in (D / (name + 'meta_i.dat')).read_text().splitlines():
        t = l.split(); o, nb = int(t[5]), int(t[6]); yield int(t[0]), float(t[1]), np.frombuffer(raw[o:o + nb], '<f4').reshape(-1, 2).astype(float)
LO, HI, LA, LB, PX = 114., 140., 30., 45., 160
im = Image.new('L', (int((HI - LO) * PX), int((LB - LA) * PX))); dr = ImageDraw.Draw(im); isles = []
for lev, area, p in sorted(((a, b, c) for a, b, c in shapes('gshhs') if a == 1 or a == 2 and c[:, 0].mean() > 135.5), key=lambda v: (v[0], -v[1])):
    if p[:, 0].max() < LO or p[:, 0].min() > HI or p[:, 1].max() < LA or p[:, 1].min() > LB: continue
    if lev == 1 and area < 3000 and not (130 < p[:, 0].mean() < 135 and p[:, 1].mean() < 34.5 and area > 900):
        isles.append((area, p)); continue
    dr.polygon([((a - LO) * PX, (LB - b) * PX) for a, b in p], fill=0 if lev == 2 else 255)
main = np.asarray(im) > 0
px = np.clip(((lonlat[..., 0] - LO) * PX).astype(int), 0, main.shape[1] - 1); py = np.clip(((LB - lonlat[..., 1]) * PX).astype(int), 0, main.shape[0] - 1)
land = main[py, px]
land &= ~(~jp & (lonlat[..., 0] > 129.3) & (lonlat[..., 1] < 34.9)) & ~(~jp & (lonlat[..., 0] > 130.9) & (lonlat[..., 1] < 42)) & ~(jp & (lonlat[..., 0] < 129.68) & (lonlat[..., 1] > 34.8))
land &= ~(jp & ((lonlat[..., 1] > 35.82) | (lonlat[..., 0] > 136.25)))   # 노토 너머는 지도 밖

# 섬: 이름, 경도, 위도, 가로·세로 크기(배), 가운데 칸. 해전의 섬은 거점이 설 만큼 키우고 벌려 놓는다(게임적 허용)
ISLE = """
진도 126.25 34.45 2.3 1.7 55 191
완도 126.70 34.35 1.7 1.5 79 201
고금도 126.80 34.42 1.7 1.5 87 196
절이도 127.17 34.45 1.7 1.5 96 199
돌산도 127.76 34.65 3.0 2.4 111 195
남해도 127.92 34.80 1.35 1.25 123 183
거제도 128.62 34.87 1.35 1.25 153 179
한산도 128.49 34.79 2.6 2.4 143 189
가덕도 128.83 35.04 2.3 2.0 155 163
강화도 126.45 37.70 1.0 1.0 68 82
"""
tree = {n: cKDTree(LL[n].reshape(-1, 2) * [.8, 1]) for n in LL}
def fwd(ll, who='K'):
    i = tree[who].query(np.atleast_2d(ll) * [.8, 1])[1]; return np.c_[gx.ravel()[i], gy.ravel()[i]]
def paint(poly, v=1):
    m = Image.new('L', (S * F, S * F)); ImageDraw.Draw(m).polygon([((a + .5) * F, (b + .5) * F) for a, b in poly], fill=1); return np.asarray(m) > 0
names = np.zeros((S * F, S * F), np.uint8)
for i, l in enumerate(ISLE.strip().splitlines()):
    n, a, b, kx, ky, X, Y = l.split(); a, b, kx, ky, X, Y = map(float, (a, b, kx, ky, X, Y))
    q = min((q for q in isles if q[0] > 5), key=lambda q: np.hypot((q[1][:, 0].min() + q[1][:, 0].max()) / 2 - a, (q[1][:, 1].min() + q[1][:, 1].max()) / 2 - b))
    c = fwd(q[1]); m = c.mean(0); c = (c - (c.min(0) + c.max(0)) / 2) * [kx, ky] + [X, Y]; print(n, '넓이', round(q[0]), '가운데', m.round(1), '칸', round(paint(c).sum() / F / F, 1)); names[paint(c)] = i + 1
def near(a, b, big=30):
    return min((q for q in isles if q[0] > big), key=lambda q: np.hypot((q[1][:, 0].min() + q[1][:, 0].max()) / 2 - a, (q[1][:, 1].min() + q[1][:, 1].max()) / 2 - b))[1]
def round_isle(x, y, rx, ry, seed):   # v1처럼 둥글고 넉넉한 섬. 물가만 조금 들쭉날쭉하게 한다
    r = np.random.default_rng(seed); u = np.linspace(0, 2 * np.pi, 160, endpoint=False); k = 1 + sum(r.normal(0, .16 / f) * np.sin(f * u + r.uniform(0, 6.3)) for f in range(2, 14))
    return np.c_[x + rx * k * np.cos(u), y + ry * k * np.sin(u)]
names[paint(round_isle(171, 190, 6.8, 9.5, 5))] = 20   # 대마도
names[paint(round_isle(179.5, 202.5, 2.6, 2.4, 2))] = 21   # 이키
names[paint(round_isle(194, 70, 7.8, 7.4, 8))] = 22      # 울릉도
names[paint(round_isle(208, 79, 1.7, 1.5, 3))] = 23      # 독도
np.savez(OUT / 'fine.npz', land=land, names=names, lon=lonlat[..., 0], lat=lonlat[..., 1], jp=jp)
v = np.zeros((S * F, S * F, 3), np.uint8); v[:] = (60, 105, 150); v[land] = (205, 195, 150); v[names > 0] = (170, 190, 120)
img = Image.fromarray(v).resize((int(S * F * RATIO), S * F), Image.LANCZOS); d = ImageDraw.Draw(img); ft = ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf', 15)
for s in (KEY, JKEY):
    for l in s.strip().splitlines():
        r = l.split(None, 4); x, y = (float(r[2]) + .5) * F * RATIO, (float(r[3]) + .5) * F; d.ellipse([x - 3, y - 3, x + 3, y + 3], fill=(220, 40, 40)); d.text((x + 5, y - 8), r[4], font=ft, fill=(20, 20, 20))
img.save(OUT / 'outline.png')
