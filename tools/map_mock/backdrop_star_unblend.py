# -*- coding: utf-8 -*-
"""제미나이 별표(반투명한 흰 네 꼭지 별)를 덮개의 셈을 거꾸로 해서 지운다. 해안선 위의 별에 쓴다. 다른 도구는 해안을 번지게 한다.
  backdrop_star_unblend.py <받은 그림> <결과.webp> <별 가운데 x,y> <확인.png>
별의 자리·크기·진하기는 테두리에서 밝기가 가장 크게 뛰는 모양과, 테두리 안팎이 같아지는 값으로 찾는다."""
import sys, numpy as np
from PIL import Image
from scipy.ndimage import binary_dilation
src, out, at, chk = sys.argv[1:]; cx, cy = map(int, at.split(',')); H = 40
im = np.asarray(Image.open(src).convert('RGB')).astype(float); box = im[cy-H:cy+H, cx-H:cx+H].copy()
S = 5; g = (np.arange(2*H*S) + .5) / S - H; X, Y = np.meshgrid(g, g)
def mask(dx, dy, r, w):   # 네 귀퉁이를 가운데로 한 원 넷의 바깥 = 오목한 별. 꼭지는 24/31에서 잘려 있다
    x, y = abs(X-dx), abs(Y-dy); m = (x < r*24/31) & (y < r*24/31) & (np.hypot(x-r, y-r) >= r-w)
    return m.reshape(2*H, S, 2*H, S).mean((1, 3))
def back(p):
    a = (mask(*p[:4]) * np.clip(p[4], 0, .95))[..., None]; return (box - 255*a) / (1 - a)
def rim(q):   # 별 테두리 바로 안과 바로 밖의 점(두 칸 사이)
    m = mask(*q); full, none = m > .98, m < .02; A, B = [], []
    for ax in (0, 1):
        for d in (2, -2): A.append(full & np.roll(none, d, ax)); B.append((d, ax))
    return A, B
def jump(img, q):   # 안 - 밖
    A, B = rim(q); return np.concatenate([(img - np.roll(img, d, ax))[a] for a, (d, ax) in zip(A, B)])
def sharp(q): v = jump(box, q).mean(1); return np.minimum(v, 60).mean() if len(v) > 40 else -9   # 모양이 맞을수록 테두리 전체가 밝게 뛴다
Q = [(x, y, r, w) for x in (-1, 0, 1) for y in (-1, 0, 1) for r in range(18, 40) for w in (0, 1)]
top = max(map(sharp, Q)); near = [q for q in Q if sharp(q) > top * .98]; q = max(near, key=lambda q: mask(*q).sum())   # 비슷하면 별을 다 덮는 큰 것
a = min(np.arange(.1, .9, .005), key=lambda a: np.abs(np.median(jump(np.where(mask(*q)[..., None] > .5, (box - 255*a) / (1 - a), box), q), 0)).sum())
class best: x = (*q, a)
print('별 자리·크기·꼭지 폭·진하기', np.round(best.x, 2), '테두리 뜀', round(top, 1)); assert top > 15, '별을 못 찾음: 가운데 자리를 다시 본다'
b = np.clip(back(best.x), 0, 255); m = mask(*best.x[:4]); edge = binary_dilation((m > .02) & (m < .98))   # 가장자리는 이웃의 가운데 값으로
p = np.pad(b, ((1, 1), (1, 1), (0, 0)), 'edge'); med = np.median([p[1+j:1+j+2*H, 1+i:1+i+2*H] for j in (-1, 0, 1) for i in (-1, 0, 1)], 0); b[edge] = med[edge]
res = im.copy(); res[cy-H:cy+H, cx-H:cx+H] = b; Image.fromarray(res.round().astype('uint8')).save(out, quality=95)
v = np.hstack([box, b]); v = np.clip(v * 1.6, 0, 255).astype('uint8'); Image.fromarray(v).resize((1280, 640), 0).save(chk)
