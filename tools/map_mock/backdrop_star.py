# -*- coding: utf-8 -*-
"""받은 둘레 그림 오른쪽 아래의 Gemini 별표를 둘레의 무늬로 메운다. 원본은 고치지 않는다(결과 이름이 달라야 한다). 끝나면 결과를 눈으로 본다.
  uv run --no-project --with pillow --with numpy --with scipy python -X utf8 tools/map_mock/backdrop_star.py <받은 그림> <둘레_id.webp> <별을 감싼 x0,y0,x1,y1> [확인.png]"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import binary_dilation, gaussian_filter
src, dst = Path(sys.argv[1]), Path(sys.argv[2]); x0, y0, x1, y1 = map(int, sys.argv[3].split(','))
if src.resolve() == dst.resolve(): sys.exit('원본을 덮지 않는다: 결과 이름을 다르게 적는다')
a = np.asarray(Image.open(src).convert('RGB')).astype(float); H, W = a.shape[:2]; w, h = x1 - x0, y1 - y0
if not (0 <= x0 < x1 <= W and 0 <= y0 < y1 <= H) or max(w, h) > 260: sys.exit('네모가 그림 밖이거나 너무 크다')
P = 60; u0, v0, u1, v1 = max(0, x0 - w - P), max(0, y0 - P), min(W, x1 + P), min(H, y1 + P); c = a[v0:v1, u0:u1].copy(); g = c.mean(2)
box = np.zeros(g.shape, bool); box[y0 - v0:y1 - v0, x0 - u0:x1 - u0] = True
base = gaussian_filter(np.where(box, 0, g), 20) / np.maximum(gaussian_filter((~box).astype(float), 20), 1e-3)   # 별이 없을 때의 밝기
m = binary_dilation(box & (g > base + 12), iterations=7)
if not m.any(): sys.exit('네모 안에서 별표를 찾지 못했다: 자리를 다시 본다')
f = c.copy(); f[m] = c[~m].mean(0)
for s in (24, 12, 6, 3, 2, 1):
    for _ in range(60 if s > 6 else 120):
        z = np.stack([gaussian_filter(f[..., k], s) for k in range(3)], 2); f[m] = z[m]
hi = c - np.stack([gaussian_filter(c[..., k], 4) for k in range(3)], 2); grain = np.roll(hi, w, 1); fade = np.minimum(1, gaussian_filter(m.astype(float), 2)[..., None] * 1.2)   # 왼쪽 옆의 잔무늬를 옮겨 온다
a[v0:v1, u0:u1] = np.where(m[..., None], f + grain * fade, c); out = Image.fromarray(np.clip(a + .5, 0, 255).astype(np.uint8)); out.save(dst, quality=95, method=4); print('지운 점', int(m.sum()))
if len(sys.argv) > 4: out.crop((u0, v0, u1, v1)).resize(((u1 - u0) * 3, (v1 - v0) * 3)).point(lambda v: min(255, int(v * 2))).save(sys.argv[4])
