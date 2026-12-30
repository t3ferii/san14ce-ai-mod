# -*- coding: utf-8 -*-
"""해안선 위에 앉은 Gemini 별표를 벗긴다. backdrop_star.py는 둘레 무늬로 메우므로 선이 흐려진다. 별표는 흰색을 늘 같은 비율로 섞은 것이라, 매끈한 바다에 있는 별표에서 그 비율을 재서 되돌린다.
  uv run --no-project --with pillow --with numpy --with scipy python -X utf8 tools/map_mock/backdrop_unstar.py <별표가 바다에 있는 그림> <x0,y0,x1,y1> <벗길 그림> <결과> [확인.png]     두 그림은 크기와 별표 자리가 같아야 한다. 원본은 고치지 않는다"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import binary_dilation, binary_erosion, gaussian_filter
ref, box, src, dst = sys.argv[1], [int(v) for v in sys.argv[2].split(',')], sys.argv[3], sys.argv[4]; x0, y0, x1, y1 = box
if Path(src).resolve() == Path(dst).resolve(): sys.exit('원본을 덮지 않는다')
r, a = (np.asarray(Image.open(p).convert('RGB')).astype(float) for p in (ref, src))
if r.shape != a.shape: sys.exit('두 그림의 크기가 다르다')
P = 50; u0, v0, u1, v1 = x0 - P, y0 - P, x1 + P, y1 + P; c = r[v0:v1, u0:u1]; g = c.mean(2); yy, xx = np.mgrid[0:g.shape[0], 0:g.shape[1]]
out = np.ones(g.shape, bool); out[P - 6:-P + 6, P - 6:-P + 6] = False   # 별이 없을 때의 밝기 = 둘레에서 맞춘 이차 곡면
X = np.stack([np.ones(g.size), xx.ravel(), yy.ravel(), (xx * yy).ravel(), (xx ** 2).ravel(), (yy ** 2).ravel()], 1).astype(float); k = np.linalg.lstsq(X[out.ravel()], g[out], rcond=None)[0]; base = (X @ k).reshape(g.shape)
al = np.clip((g - base) / (255 - base), 0, .95); al[out] = 0; al[al < .02] = 0
s = a[v0:v1, u0:u1]; f = np.clip((s - 255 * al[..., None]) / (1 - al[..., None]), 0, 255)
star = gaussian_filter(al, 1) > .1; ring = binary_dilation(star, iterations=4) & ~binary_erosion(star, iterations=2); w = gaussian_filter((~ring).astype(float), 1.6)[..., None]   # 테두리의 반쯤 섞인 점은 비율이 두 그림에서 조금 달라 옆의 색으로 채운다
near = np.stack([gaussian_filter(np.where(ring, 0, f[..., k]), 1.6) for k in range(3)], 2) / np.maximum(w, 1e-3); f[ring] = near[ring]; a[v0:v1, u0:u1] = f
im = Image.fromarray((a + .5).astype(np.uint8)); im.save(dst, quality=95, method=4); print('가장 진한 비율 %.2f, 바꾼 점 %d' % (al.max(), (al > 0).sum()))
if len(sys.argv) > 5: im.crop((u0 - 60, v0 - 60, 2000, 1500)).resize(((2000 - u0 + 60) * 3, (1500 - v0 + 60) * 3)).save(sys.argv[5])
