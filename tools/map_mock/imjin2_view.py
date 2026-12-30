# -*- coding: utf-8 -*-
"""임진왜란 프리셋 2 그림: 게임과 같은 칸 비율(702 : 810.6)의 육각 칸.
  ... imjin2_view.py <폴더> <결과.png> [x0 y0 x1 y1 칸높이] [--grid]"""
import json, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
A = [a for a in sys.argv[1:] if a not in ('--grid', '--area')]; GRID = '--grid' in sys.argv; P = Path(A[0]); T = np.load(P / 'T.npy'); S = 220
x0, y0, x1, y1, H = map(int, A[2:7]) if len(A) > 6 else (0, 0, 219, 219, 9)
Q = 2; HH = H * Q; W = HH * 702 / 810.6; R = HH / np.sqrt(3)
C = {22: (10, 10, 10), 23: (10, 10, 10), 15: (196, 150, 100), 16: (150, 120, 100), 17: (150, 120, 100), 18: (150, 120, 100), 1: (196, 196, 128), 2: (176, 132, 78), 3: (232, 214, 158), 4: (128, 150, 112), 5: (98, 136, 78), 8: (168, 160, 104), 9: (146, 128, 88), 10: (118, 98, 72), 11: (170, 128, 76), 12: (150, 200, 215), 13: (92, 150, 190), 14: (44, 88, 132), 19: (74, 62, 54), 20: (96, 82, 74), 21: (140, 178, 196), 24: (24, 190, 200)}
rng = np.random.default_rng(3); jit = rng.integers(-7, 8, (S, S))
wd, ht = int((x1 - x0) * W + 2 * R), int((y1 - y0 + 1.5) * HH); im = Image.new('RGB', (wd, ht), C[14]); d = ImageDraw.Draw(im)
at = lambda x, y: ((x - x0) * W + R, (y - y0 + .5 + (.5 if x % 2 == 0 else 0)) * HH)
hexa = [(R * np.cos(a), R * np.sin(a)) for a in np.arange(6) * np.pi / 3]
for y in range(max(0, y0 - 1), min(S, y1 + 2)):
    for x in range(x0, x1 + 1):
        t = int(T[y, x]); c = np.array(C[t]); j = jit[y, x] * (.25 if t in (14, 13) else 1.0); cx, cy = at(x, y)
        d.polygon([(cx + a * 1.04, cy + b * 1.04) for a, b in hexa], fill=tuple(np.clip(c + j, 0, 255).astype(int)))
        s = R
        if t in (9, 10, 19, 20):
            k = {9: .5, 10: .68, 19: .95, 20: .7}[t] * s; dk, lt = (tuple(np.clip(c - 34, 0, 255).astype(int)), tuple(np.clip(c + 30, 0, 255).astype(int)))
            d.polygon([(cx, cy - k), (cx - k * .9, cy + k * .55), (cx, cy + k * .55)], fill=lt); d.polygon([(cx, cy - k), (cx + k * .9, cy + k * .55), (cx, cy + k * .55)], fill=dk)
        elif t in (21, 24):
            for q in (-.35, .25): d.line([(cx - s * .6, cy + q * s), (cx - s * .2, cy + (q - .2) * s), (cx + s * .2, cy + q * s), (cx + s * .6, cy + (q - .2) * s)], fill=(245, 250, 250), width=max(1, Q * H // 12))
        elif t == 5: d.ellipse([cx - s * .4, cy - s * .45, cx + s * .4, cy + s * .35], fill=(70, 108, 58))
if (P / 'A.npy').exists() and '--area' in sys.argv:   # 영역 경계(흰 줄)
    Z = np.load(P / 'A.npy'); V = [(R * np.cos(a), R * np.sin(a)) for a in np.arange(6) * np.pi / 3]
    for y in range(max(0, y0), min(S, y1 + 1)):
        for x in range(x0, x1 + 1):
            o = -1 if x & 1 else 0; cx, cy = at(x, y)
            for (a, b), (i, j) in {(x, y + 1): (1, 2), (x + 1, y + o + 1): (0, 1), (x + 1, y + o): (5, 0)}.items():
                if 0 <= a < S and 0 <= b < S and Z[b, a] != Z[y, x]: d.line([cx + V[i][0], cy + V[i][1], cx + V[j][0], cy + V[j][1]], fill=(255, 255, 255), width=Q * 2)
im = im.resize((wd // Q, ht // Q), Image.LANCZOS); d = ImageDraw.Draw(im); font = lambda n: ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf', n)
pos = lambda x, y: tuple(v / Q for v in at(x, y))
def text(x, y, s, n, fill=(255, 255, 255)): d.text((x, y), s, font=font(n), fill=fill, anchor='mm', stroke_width=max(2, n // 7), stroke_fill=(20, 18, 16))
J = json.load(open(P / 'sites.json', encoding='utf-8')); k = H / 9
if (P / 'places.json').exists():
    for p in json.load(open(P / 'places.json', encoding='utf-8')):
        x, y = p['x'], p['y']
        if not (x0 <= x <= x1 and y0 <= y <= y1): continue
        a, b = pos(x, y); r = H * (.95 if p['k'] == 16 else .5)
        col = {'조선': (79, 127, 208), '의병': (108, 192, 74), '명': (224, 177, 58), '일본': (208, 83, 63), '여진': (122, 135, 145), '도쿠가와': (154, 99, 201), '대마': (199, 123, 59)}.get(p.get('f'), (240, 240, 240))
        if p['k'] == 16: d.rectangle([a - r, b - r, a + r, b + r], fill=col, outline=(10, 10, 10), width=2); text(a, b - r - 8 * k ** .5, p['n'], int(13 * k ** .6))
        elif p['k'] == 17: d.rectangle([a - r, b - r, a + r, b + r], fill=(240, 120, 240), outline=(10, 10, 10)); text(a, b + r + 7 * k ** .5, p['n'], int(10 * k ** .6), (255, 215, 255))
        else: d.ellipse([a - r, b - r, a + r, b + r], fill=(255, 226, 90), outline=(10, 10, 10)); text(a, b + r + 7 * k ** .5, p['n'], int(10 * k ** .6), (255, 240, 170))
else:
    for n, (x, y) in J['where'].items():
        if x0 <= x <= x1 and y0 <= y <= y1: a, b = pos(x, y); text(a, b, n, 10, (255, 240, 170))
if GRID:
    for x in range(x0, x1 + 1):
        if x % 10 == 0: a = pos(x, y0)[0]; d.line([a, 0, a, im.height], fill=(230, 60, 60)); d.text((a, 1), str(x), font=font(10), fill=(255, 255, 0))
    for y in range(y0, y1 + 1):
        if y % 10 == 0: b = pos(x0, y)[1]; d.line([0, b, im.width, b], fill=(230, 60, 60)); d.text((1, b), str(y), font=font(10), fill=(255, 255, 0))
im.save(A[1]); print(im.size)
