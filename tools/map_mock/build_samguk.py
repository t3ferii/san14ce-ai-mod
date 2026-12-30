# -*- coding: utf-8 -*-
"""삼국시대 전장(samguk)의 해안선(imjin1226-36): 만주·한반도·화북평야를 220x220칸에 넣는다. 게임 파일은 읽지 않는다. 다음은 samguk_land.py.

  uv run --no-project --with basemap-data --with numpy --with scipy --with pillow python -X utf8 tools/map_mock/build_samguk.py <출력 폴더>

실제 해안선(GSHHS)을 KEY(경위도 -> 지도 칸)로 부드럽게 옮긴다. 서해와 북쪽 초원을 좁히고 한반도 남쪽은 조금 넓힌다."""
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
121.0 40.85 39.7 79.0 금주만
121.8 41.6 51.5 66.4 광녕
123.4 41.8 79.3 62.8 심양
125.2 44.4 116.9 19.6 농안
124.0 42.5 89.2 50.2 철령
126.5 43.8 142.5 28.6 길림
123.2 41.27 75.2 71.8 요양
122.1 40.6 57.5 84.4 영구
121.25 38.75 48.6 117.0 여순
123.2 39.7 77.3 101.5 장하
124.35 40.0 97.1 97.0 압록강
126.2 41.1 134.6 73.6 국내
125.35 41.27 116.9 70.0 환인
128.1 42.0 170.2 59.2 백두산
124.6 39.65 101.0 103.3 철산
125.4 39.45 113.9 106.0 안주
125.75 39.03 120.8 115.0 평양
125.1 38.7 101.4 122.0 진남포
124.7 38.12 88.7 133.0 장산곶
125.7 37.95 113.9 136.0 해주
130.65 42.3 209.2 57.4 두만강
129.8 42.85 200.8 44.8 종성
129.7 41.55 200.8 73.6 경성
129.75 40.9 200.8 86.2 무수단
129.2 40.65 191.1 89.8 길주
128.2 40.02 174.2 98.8 북청
127.6 39.78 162.3 102.4 함흥
127.45 39.2 158.5 113.2 원산
128.1 38.75 166.5 122.0 통천
128.6 38.2 177.0 132.0 속초
128.95 37.75 185.4 141.0 강릉
129.35 37.1 193.7 150.7 울진
129.42 36.5 196.9 160.4 영해
129.57 36.08 200.8 167.4 호미곶
129.45 35.6 199.0 177.1 울산
129.1 35.1 191.6 185.9 부산
128.42 34.82 174.9 192.9 통영
128.05 34.93 165.4 189.4 사천
127.75 34.62 157.0 197.3 여수
127.28 34.45 145.5 200.0 고흥
126.52 34.3 126.6 203.5 땅끝
126.3 34.75 118.2 193.8 목포
126.4 35.4 119.2 180.6 영광
126.55 35.95 122.4 169.2 군산
126.45 36.4 120.3 159.5 보령
126.13 36.8 110.8 152.4 태안
126.8 36.95 128.6 148.9 아산만
126.6 37.45 126.6 142.8 인천
126.6 37.8 126.6 137.0 임진강
127.0 37.55 139.1 141.0 한강
127.9 37.0 158.0 149.8 충주
128.6 35.87 177.0 170.9 대구
127.15 35.82 137.0 171.8 전주
119.8 40.0 37.0 91.0 산해관
116.4 39.9 21.0 100.0 계
115.2 40.6 10.0 86.0 상곡
117.7 38.8 30.0 118.0 발해만
119.0 37.6 42.0 138.0 황하어귀
120.75 37.82 55.0 134.0 등주
119.9 37.2 49.0 145.0 내주
122.6 37.4 73.0 142.0 성산각
122.4 36.9 70.0 151.0 석도
120.35 36.1 54.0 165.0 교주만
119.3 35.1 43.0 182.0 해주만
120.6 33.5 52.0 208.0 강소
117.0 36.65 26.0 155.0 제남
115.0 38.5 11.0 122.0 중산
114.4 36.3 9.0 160.0 업
117.2 34.3 26.0 196.0 팽성
114.5 34.5 9.0 193.0 하남
120.5 43.5 48.0 33.0 요서북
117.0 43.0 20.0 45.0 초원
"""
def table(s): a = [l.split() for l in s.strip().splitlines()]; return np.array([[float(v) for v in r[:4]] for r in a])
def tps(P, Q, sm): return RBFInterpolator(P, Q, kernel='thin_plate_spline', smoothing=sm)
K = table(KEY)
SC = np.array([1, 1 / RATIO])   # 가로를 세로와 같은 자로
geo = lambda ll: np.c_[(ll[:, 0] - 127) * .8, ll[:, 1] - 37]
ungeo = lambda q: np.c_[q[:, 0] / .8 + 127, q[:, 1] + 37]
inv = {n: tps(k[:, 2:] * SC, geo(k[:, :2]), 1.5) for n, k in (('K', K),)}
gx, gy = np.meshgrid((np.arange(S * F) + .5) / F - .5, (np.arange(S * F) + .5) / F - .5)   # 눈금마다의 칸 좌표
cs = np.c_[gx.ravel(), gy.ravel()]
LL = {n: ungeo(f(cs * SC)).reshape(S * F, S * F, 2) for n, f in inv.items()}
jp = np.zeros_like(gx, bool)
lonlat = LL['K']

# ── 2. 뭍과 바다 ──
def shapes(name):
    raw = (D / (name + '_i.dat')).read_bytes()
    for l in (D / (name + 'meta_i.dat')).read_text().splitlines():
        t = l.split(); o, nb = int(t[5]), int(t[6]); yield int(t[0]), float(t[1]), np.frombuffer(raw[o:o + nb], '<f4').reshape(-1, 2).astype(float)
LO, HI, LA, LB, PX = 108., 140., 30., 48., 160
im = Image.new('L', (int((HI - LO) * PX), int((LB - LA) * PX))); dr = ImageDraw.Draw(im); isles = []
for lev, area, p in sorted(((a, b, c) for a, b, c in shapes('gshhs') if a == 1 or a == 2 and c[:, 0].mean() > 135.5), key=lambda v: (v[0], -v[1])):
    if p[:, 0].max() < LO or p[:, 0].min() > HI or p[:, 1].max() < LA or p[:, 1].min() > LB: continue
    if lev == 1 and area < 3000 and not (130 < p[:, 0].mean() < 135 and p[:, 1].mean() < 34.5 and area > 900):
        isles.append((area, p)); continue
    dr.polygon([((a - LO) * PX, (LB - b) * PX) for a, b in p], fill=0 if lev == 2 else 255)
main = np.asarray(im) > 0
px = np.clip(((lonlat[..., 0] - LO) * PX).astype(int), 0, main.shape[1] - 1); py = np.clip(((LB - lonlat[..., 1]) * PX).astype(int), 0, main.shape[0] - 1)
land = main[py, px]
land &= ~(~jp & (lonlat[..., 0] > 129.3) & (lonlat[..., 1] < 34.9)) & ~(~jp & (lonlat[..., 0] > 130.9) & (lonlat[..., 1] < 42))

# 섬: 이름, 경도, 위도, 가로·세로 크기(배), 가운데 칸. 해전의 섬은 거점이 설 만큼 키우고 벌려 놓는다(게임적 허용)
ISLE = """
강화도 126.45 37.70 1.6 1.6 118 141
진도 126.25 34.45 1.4 1.2 113 198
거제도 128.62 34.87 1.2 1.2 188 197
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
names[paint(round_isle(124, 212, 9.5, 5, 5))] = 20
names[paint(round_isle(206, 124, 7.6, 6.6, 8))] = 22
names[paint(round_isle(214, 139, 1.7, 1.5, 3))] = 23
land &= ~((lonlat[...,0] > 128.7) & (lonlat[...,1] < 34.95)) & ~((lonlat[..., 0] > 130.2) & (lonlat[..., 1] < 41.8))
np.savez(OUT / 'fine.npz', land=land, names=names, lon=lonlat[..., 0], lat=lonlat[..., 1], jp=jp)
print("뭍", int((land | (names > 0)).sum() / F / F))
