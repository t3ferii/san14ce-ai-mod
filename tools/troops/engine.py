"""수레 병기와 짐승의 공통 틀. prism = 옆그림의 볼록한 꼴을 x 쪽으로 늘인 판, wheel = 바퀴, crew = 곁에서 부리는 군사(뼈 m1..: 몸, 팔, 두 다리)"""
import math

import numpy as np
from PIL import Image

from carve import ROOT, Atlas, Carve, degap, views


class Engine:
    def __init__(s, name, front, back, ground, top, wheels=(), atlas=1536, paste=None, keep=False):
        v = s.v = views(name); s.keep = keep; v0 = {k: degap(degap(q), 160, 14, 3) for k, q in views(name).items()}          # keep = 사람은 덧칠하기 전의 그림에서 입힌다
        for dst, (y0, y1, x0, x1), im, (a0, a1, b0, b1), flip in paste or ():
            q = v[im][a0:a1, b0:b1]; q = q[:, ::-1] if flip else q
            v[dst][y0:y1, x0:x1] = np.asarray(Image.fromarray(q.copy()).resize((x1 - x0, y1 - y0), Image.LANCZOS))
        al = np.asarray(Image.open(ROOT / '자름' / f'{name}_side.png'))[:, :, 3]
        Y, X = np.mgrid[:al.shape[0], :al.shape[1]]
        for x, y, r in wheels:                                   # 바큇살 사이는 어둡게
            m = ((X - x) ** 2 + (Y - y) ** 2 < (r * .8) ** 2) & (al == 0); v['side'][m] = (34, 28, 22)
        for k in ('top', 'side', 'front', 'back') if keep else ():
            g = v[k].astype(int); v[k][(g.min(2) > 172) & (np.ptp(g, 2) < 12)] = (62, 48, 36)
        for k in ('top', 'side', 'front', 'back'):                # 틀 사이로 비친 흰 바탕은 어두운 나무색으로
            q = v[k].astype(int); v[k][(q.min(2) > 205) & (np.ptp(q, 2) < 14)] = (62, 48, 36)
        a = s.a = Atlas(atlas)
        for k in ('side', 'front', 'back', 'top'):
            a.add(k, v[k])
        if keep:
            a.add('side0', v0['side']); a.add('front0', v0['front'])
        a.add('wood', np.asarray(Image.open(ROOT / '질감' / 'wood_trim.png').convert('RGB').resize((24, 24))))
        s.c = Carve(a, front, back, ground, top); s.GR = ground; s.b = dict(body=0)

    def bone(s, n, at, par='body'):
        s.b[n] = s.c.bone(n, at, par)

    def prism(s, bone, poly, x0, x1, **lay):
        c = s.c; c.cur = s.b[bone]; lay = lay or {}
        m = np.mean(poly, 0); M = np.array([(x0 + x1) / 2, m[0], c.gr - m[1]])
        P = lambda x: [(x, y, c.gr - p) for y, p in poly]
        A, B = P(x0), P(x1); n = len(poly)
        for q in [A, B] + [[A[k], A[(k + 1) % n], B[(k + 1) % n], B[k]] for k in range(n)]:
            c.face(q, np.mean(q, 0) - M, lay, 0)

    def beam(s, bone, a, b, w, x0, x1, **lay):
        """옆그림에서 a에서 b로 가는 두께 w의 막대"""
        d = np.array([b[0] - a[0], b[1] - a[1]], float); d /= np.linalg.norm(d); n = np.array([-d[1], d[0]]) * w / 2
        s.prism(bone, [tuple(np.add(a, n)), tuple(np.add(b, n)), tuple(np.subtract(b, n)), tuple(np.subtract(a, n))], x0, x1, **lay)

    def wheel(s, bone, x, y, r, xs, half, hub=1.0, n=18):
        pts = [(x + r * math.cos(2 * math.pi * k / n), y + r * math.sin(2 * math.pi * k / n)) for k in range(n)]
        for sx in xs:
            s.prism(bone, pts, sx - half, sx + half, only=('side',)); s.prism(bone, [(x + r * .16 * math.cos(math.pi * k / 4), y + r * .16 * math.sin(math.pi * k / 4)) for k in range(8)], sx - half - 9 * hub, sx + half + 9 * hub, only=('side',))

    def tube(s, bone, sts, n=16, **k):
        s.c.cur = s.b[bone]; s.c.loft(sts, n=n, **k)

    def strip(s, bone, K, n=8, only=('side',), **lay):
        """옆그림의 뼈대를 따라가는 관: K = [(가로, 높이, x, 반굵기[, x쪽 반굵기])]"""
        R = []
        for i, k in enumerate(K):
            a, b = K[max(i - 1, 0)], K[min(i + 1, len(K) - 1)]; d = np.array([b[0] - a[0], b[1] - a[1]], float); d /= max(np.linalg.norm(d), 1e-6)
            y, p, x, r = k[:4]; R.append(((y + d[1] * r, p - d[0] * r), (y - d[1] * r, p + d[0] * r), x, k[4] if len(k) > 4 else r))
        s.tube(bone, R, n, lay=dict(only=only, **lay))

    def crew(s, i, X, fcx, rows, legs, arms, hip, mirror=1, dy=0, side=True, fdy=0, gap=17, legs2=None, bcx=None):
        """X = 설 자리, fcx = 앞그림에서 그 사람의 가운데, rows = [(높이, 앞, 뒤, 반폭)], legs = [(높이, 앞, 뒤, 반폭)] 한 다리, arms = [[(x, 가로, 높이, 두께)...]]"""
        c = s.c; n = f'm{i}'
        s.bone(n, (X, hip[0] + dy, s.GR)); s.bone(n + 'u', (X, hip[0] + dy, hip[1]), n); s.bone(n + 'r', (X - gap + 1, hip[0] + dy, hip[1]), n); s.bone(n + 'l', (X + gap - 1, hip[0] + dy, hip[1]), n)
        off = dict(front_off=(c.front[0] + X - fcx, fdy), side_off=(dy, 0))
        if s.keep: off.update(side='side0', front='front0')
        see = ('front', 'side')
        if bcx is not None: see += ('back',); off['back_off'] = c.back[0] - X - bcx
        c.cur = s.b[n + 'u']; R = lambda K, cx: [((b + dy, p), (a + dy, p), cx, h) for p, a, b, h in K]
        c.loft(R(rows, X), n=12, lay=dict(only=see, **off))
        for sx, q in ((-1, 'r'), (1, 'l')):
            c.cur = s.b[n + q]; c.loft(R(legs2 if legs2 and sx < 0 else legs, X + sx * gap), n=8, lay=dict(only=('side',), **off))
        c.cur = s.b[n + 'u']
        for K in arms:
            Q = []
            for k, (x, y, p, r) in enumerate(K):
                a, b = K[max(k - 1, 0)], K[min(k + 1, len(K) - 1)]
                d = np.array([b[1] - a[1], b[2] - a[2]], float); d /= max(np.linalg.norm(d), 1e-6)
                Q.append(((y + dy + d[1] * r, p - d[0] * r), (y + dy - d[1] * r, p + d[0] * r), X + x, r))
            c.loft(Q, n=7, lay=dict(only=('side',), **off))

    def save(s, path, metre, mid):
        s.c.save(path, metre, mid)
