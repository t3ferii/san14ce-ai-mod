"""한 사람이 팔을 벌리고 선 원화(앞·옆·뒤 높이가 같음)를 줄마다 재어 깎는 틀. 뼈 이름과 순서는 foot.py와 같아서 동작을 함께 쓴다.
몸·머리·다리 = 앞그림의 폭 + 옆그림의 앞뒤. 팔 = 앞그림에서 오른팔(-x)만 재어 만들고 왼쪽에 비춘 뒤 몸 쪽으로 내린다."""
import math

import numpy as np
from PIL import Image

from carve import ROOT, Atlas, Carve, degap, views
from foot import Foot


def runs(row):
    d = np.flatnonzero(np.diff(np.concatenate([[0], row.astype(int), [0]])))
    return list(zip(d[::2], d[1::2] - 1))


class Man(Foot):
    def __init__(s, name, cx, bcx, hip, belt, neck, shoulder, elbow, hand, legx, knee, army, tuck=16, half=0, side=None, atlas=1536, paste=None, extra=None, crop=None, root=None):
        """cx/bcx = 앞/뒤 그림의 가운데, hip..knee = (앞뒤, 높이), shoulder/elbow/hand = 앞그림의 (가로, 높이), army = 팔의 앞뒤 자리 셋, tuck = 팔을 내리는 각.
        half = -1 왼쪽 윤곽만 재어 비춘다(방패가 가린 쪽), side = {높이: (앞, 뒤)} 옆그림을 손으로 잰 줄"""
        v = s.v = views(name); s.name = name; al = lambda k: np.asarray(Image.open(ROOT / '자름' / f'{name}_{k}.png'))[:, :, 3] > 0
        s.F, s.S, s.cx, s.half, s.fix = al('front'), al('side'), cx, half, sorted((side or {}).items())
        if crop: s.F[:, crop[0]:] = False; s.S[:, crop[1]:] = False           # 곁의 짐승은 재지 않는다
        if crop: AB = al('back'); AB[:, crop[2]:] = False
        else: AB = al('back')
        for dst, (y0, y1, x0, x1), im, (a0, a1, b0, b1), flip in paste or ():
            q = views(name)[im][a0:a1, b0:b1]; q = q[:, ::-1] if flip else q
            v[dst][y0:y1, x0:x1] = np.asarray(Image.fromarray(q.copy()).resize((x1 - x0, y1 - y0), Image.LANCZOS))
        if crop:
            for k in v: v[k] = degap(v[k])
            for k, x in zip(('front', 'side', 'back'), crop): v[k][:, :x] = degap(v[k][:, :x], 165, 16, 3)          # 팔과 몸 사이의 좁은 틈
        a = s.a = Atlas(atlas)
        for k in ('side', 'front', 'back', 'top'):
            a.add(k, v[k])
        for k, (im, (y0, y1, x0, x1)) in (extra or {}).items():
            a.add(k, views(name)[im][y0:y1, x0:x1])
        a.add('wood', np.asarray(Image.open(ROOT / '질감' / 'wood_trim.png').convert('RGB').resize((24, 24))))
        s.GR = np.where(s.F.any(1))[0].max(); g = lambda m: np.where(m.any(1))[0].max()
        c = s.c = Carve(a, (cx, g(s.F)), (bcx, g(AB)), s.GR, (0, v['top'].shape[0] / 2)); s.dy = g(s.S) - s.GR
        s.mid = hip[0]; s.b = dict(body=0)
        if root: s.b['body'] = c.bone(root, (0, hip[0], s.GR))
        s.tuck = math.radians(tuck)
        s.A = [np.array((x - cx, y, p), float) for (x, p), y in zip((shoulder, elbow, hand), army)]           # 오른팔의 마디(벌린 자세)
        s.R3 = [s.down(q) for q in s.A]; s.L3 = [q * (-1, 1, 1) for q in s.R3]
        for n, at, par in (('torso', (0, *belt), 'body'), ('head', (0, *neck), 'torso'), ('arm_r', s.R3[0], 'torso'), ('arm_l', s.L3[0], 'torso'), ('fore_r', s.R3[1], 'arm_r'), ('fore_l', s.L3[1], 'arm_l'), ('weapon', s.R3[2], 'fore_r'), ('shield', s.L3[2], 'fore_l'),
                           ('leg_r', (-legx, *hip), 'body'), ('leg_l', (legx, *hip), 'body'), ('shin_r', (-legx, *knee), 'leg_r'), ('shin_l', (legx, *knee), 'leg_l')):
            s.b[n] = c.bone(n, at, root if root and par == 'body' else par)

    def down(s, q):
        """벌린 오른팔의 점을 어깨 둘레로 몸 쪽으로 내린다. q = (x, 앞뒤, 그림 높이)"""
        o = s.A[0]; x, z = q[0] - o[0], -(q[2] - o[2]); C, S = math.cos(s.tuck), math.sin(s.tuck)
        return np.array((o[0] + x * C - z * S, q[1], o[2] - (x * S + z * C)))

    def sd(s, p):
        """그 높이의 옆그림 앞뒤"""
        if s.fix and s.fix[0][0] <= p <= s.fix[-1][0]:
            k = [f[0] for f in s.fix]; return tuple(float(np.interp(p, k, [f[1][i] for f in s.fix])) for i in (0, 1))
        r = max(runs(s.S[min(int(p + s.dy), s.S.shape[0] - 1)]), key=lambda q: q[1] - q[0]); return r

    def slab(s, bone, ps, n=16, wide=None, only=('front', 'back'), up=2.2, caps=(1, 1), grow=0, dep=1, **lay):
        """가운데 몸통 줄들. wide = {높이: 반폭} 팔이 붙은 줄"""
        K = []; w = sorted((wide or {}).items())
        for p in ps:
            q = next((r for r in runs(s.F[int(p)]) if r[0] <= s.cx <= r[1]), None); q = q or min(runs(s.F[int(p)]), key=lambda r: abs(sum(r) / 2 - s.cx))
            x0, x1 = q[0] - s.cx, q[1] - s.cx
            if s.half < 0: x1 = -x0
            if w and w[0][0] <= p <= w[-1][0]:
                h = float(np.interp(p, [k[0] for k in w], [k[1] for k in w])); x0, x1 = -h, h
            y0, y1 = s.sd(p); m = (y0 + y1) / 2; d = (y1 - y0) / 2 * dep
            K.append(((m + d, p), (m - d, p), (x0 + x1) / 2, (x1 - x0) / 2 + grow))
        s.c.cur = s.b[bone]; s.c.loft(K, n=n, up=up, low=up, caps=caps, lay=dict(only=only, **lay))

    def pair(s, bone, ps, n=9, only=('front', 'side', 'back'), top=None, fat=1):
        """다리: 앞그림의 왼쪽 다리를 재어 두 쪽에 쓴다. top = 옷자락 속으로 이어 올릴 높이"""
        K = []
        for p in ps:
            q = [r for r in runs(s.F[int(p)]) if r[1] < s.cx + 4 and r[1] - r[0] > 8]; q = max(q, key=lambda r: r[1] - r[0]) if q else (runs(s.F[int(p)])[0][0], s.cx - 3)
            y0, y1 = s.sd(p); K.append((p, y0, y1, (q[0] + q[1]) / 2 - s.cx, (q[1] - q[0]) / 2 * fat))
        if top is not None: K = [(top, *K[0][1:])] + K
        for sx, q in ((1, 'l'), (-1, 'r')):
            s.c.cur = s.b[f'{bone}_{q}']; s.c.loft([((b, p), (a, p), -sx * x, h) for p, a, b, x, h in K], n=n, lay=dict(only=only))

    def arm(s, upper, lower, fist=13, rmax=34, deep=.92, n=9, only=('front', 'back'), rs=None):
        """upper/lower = 어깨~팔꿈치, 팔꿈치~손의 자리(0~1). 굵기는 앞그림에서 팔에 직각으로 잰다(rs = 손으로 준 굵기 {자리: 반폭})"""
        c = s.c; A = s.A
        def at(i, t):
            o, e = A[i], A[i + 1]; q = o + (e - o) * t; d = np.array((e[0] - o[0], e[2] - o[2])); d /= np.linalg.norm(d); u = np.array((d[1], -d[0]))
            key = round(i + t, 2)
            if rs and key in rs: return q, u, rs[key], 0
            L = []
            for sg in (1, -1):
                k = 0
                while k < rmax:
                    x, p = q[0] + s.cx + sg * u[0] * (k + 1), q[2] + sg * u[1] * (k + 1)
                    if not (0 <= int(p) < s.F.shape[0] and 0 <= int(x) < s.F.shape[1] and s.F[int(p), int(x)]): break
                    k += 1
                L.append(k)
            return q, u, sum(L) / 2, (L[0] - L[1]) / 2
        n0, t0 = len(c.P), len(c.T)
        for i, ts, bone in ((0, upper, 'arm_r'), (1, lower, 'fore_r')):
            c.cur = s.b[bone]; R = []
            for t in ts:
                q, u, r, o = at(i, t); r = max(r, 6); m = np.array((q[0] + u[0] * o, q[1], s.GR - q[2] - u[1] * o))
                if t == ts[-1] and i == 1: r *= .72
                R.append([m + r * math.cos(2 * math.pi * k / n) * np.array((u[0], 0, -u[1])) + np.array((0, r * deep * math.sin(2 * math.pi * k / n), 0)) for k in range(n)])
            for a, b in zip(R, R[1:]):
                m = (np.mean(a, 0) + np.mean(b, 0)) / 2
                for k in range(n):
                    j = (k + 1) % n; q = [a[k], a[j], b[j], b[k]]; c.face(q, np.mean(q, 0) - m, dict(only=only))
            for r, r2 in ((R[0], R[1]), (R[-1], R[-2])): c.face(r, np.mean(r, 0) - np.mean(r2, 0), dict(only=only))
        n1, t1 = len(c.P), len(c.T)
        for k in range(n0, n1):                                 # 내리고, 왼쪽에 비춘다
            x, y, z = c.P[k]; q = s.down((x, y, s.GR - z)); c.P[k] = (q[0], q[1], s.GR - q[2])
        swap = {s.b['arm_r']: s.b['arm_l'], s.b['fore_r']: s.b['fore_l']}
        for k in range(n0, n1):
            x, y, z = c.P[k]; c.P.append((-x, y, z)); c.U.append(c.U[k]); c.B.append(swap[c.B[k]])
        for k in range(t0, t1):
            a, b, d = c.T[k]; o = n1 - n0; c.T.append((a + o, d + o, b + o)); c.S.append(c.S[k])

    def board(s, y, x, p, w, h, img, thick=9, bulge=0, oval=False, n=20, rim=('wood', 12, 12, 8), bone='shield'):
        """왼손 앞의 방패: 앞면에 그림 img를 통째로 입힌다. (x, p) = 가운데, w/h = 반폭/반높이, bulge = 가운데가 앞으로 나온 만큼"""
        c = s.c; c.cur = s.b[bone]; W, H = s.a.at[img][2:]
        ring = [(math.sin(2 * math.pi * k / n), math.cos(2 * math.pi * k / n)) for k in range(n)]
        if not oval: ring = [(np.sign(a) * min(abs(a) * 1.42, 1), np.sign(b) * min(abs(b) * 1.42, 1)) for a, b in ring]
        P = lambda r, d: [(x + a * w * r, y - d, s.GR - p + b * h * r) for a, b in ring]; f = lambda q: s.a.uv(img, W / 2 + (q[0] - x) / w * (W / 2 - 1), H / 2 - (q[2] - s.GR + p) / h * (H / 2 - 1))
        rs = [P(1, 0), P(.7, bulge * .6), P(.36, bulge * .92), P(.01, bulge)]
        for a, b in zip(rs, rs[1:]):
            for k in range(n):
                j = (k + 1) % n; q = [a[k], b[k], b[j], a[j]]; c.quad(q, [f(v) for v in q])
        bk = P(1, -thick); u = c.a.uv(rim[0], rim[1], rim[2])
        for k in range(n):
            j = (k + 1) % n; c.quad([rs[0][k], rs[0][j], bk[j], bk[k]], [u] * 4, 0); c.quad([bk[k], bk[j], (x, y + thick, s.GR - p)], [u] * 3, 0)

    def save(s, path, tall, top):
        s.c.save(path, tall / (s.GR - top), s.mid)
