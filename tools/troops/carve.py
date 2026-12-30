"""여섯 방향 원화의 윤곽을 따라 몸을 깎고 원화를 그대로 입힌다(블렌더 없이 numpy로).
좌표는 옆그림의 픽셀이다: 옆그림 가로 = 앞뒤(왼쪽이 앞), 세로 = 높이. 단면 하나 = (A, B, 가운데 x, 반폭): A와 B는 옆그림에서 잰 두 끝점.
마지막에 m로 바꾼다. 앞 = -Y, 왼쪽 = +X, 땅 = z 0. 무늬는 면의 방향에 맞는 그림(앞, 옆, 뒤, 위)에서 가져온다."""
from __future__ import annotations

import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = Path(r'C:\SAN14Dev\육지부대_모델')


class Atlas:
    def __init__(s, size=1024):
        s.size, s.img, s.at, s.x, s.y, s.h = size, np.full((size, size, 3), 60, np.uint8), {}, 0, 0, 0

    def add(s, name, rgb):
        h, w = rgb.shape[:2]
        if s.x + w > s.size:
            s.x, s.y, s.h = 0, s.y + s.h + 2, 0
        assert s.x + w <= s.size and s.y + h <= s.size, f'그림판이 모자람: {name}'
        s.img[s.y:s.y + h, s.x:s.x + w] = rgb
        s.at[name] = (s.x, s.y, w, h)
        s.x += w + 2
        s.h = max(s.h, h)

    def uv(s, name, px, py):
        x, y, w, h = s.at[name]
        return (x + min(max(px, .5), w - .5)) / s.size, 1 - (y + min(max(py, .5), h - .5)) / s.size


class Carve:
    """view = {그림: (가운데 x의 픽셀, 땅의 픽셀)}, 위 그림은 (앞뒤 어긋남, 가운데 줄)"""

    def __init__(s, atlas, front, back, ground, top):
        s.a, s.front, s.back, s.gr, s.top = atlas, front, back, ground, top
        s.P, s.U, s.T, s.B, s.S, s.bones, s.cur = [], [], [], [], [], [('body', None, (0, 0, 0))], 0

    def bone(s, name, at, parent='body'):
        """at = (x, 옆그림 가로, 옆그림 세로)"""
        s.bones.append((name, parent, (at[0], at[1], s.gr - at[2])))
        return len(s.bones) - 1

    def view(s, n, lay):
        """면의 방향 -> 그림 이름"""
        w = dict(side=abs(n[0]), front=-n[1], back=n[1], top=n[2] * .98)
        if 'only' in lay:
            w = {k: w[k] for k in lay['only']}
        return max(w, key=w.get)

    def uv(s, v, p, lay):
        x, y, z = p
        img = lay.get(v, v)
        py = s.gr - z
        if v == 'side':
            return s.a.uv(img, y - lay.get('side_off', (0, 0))[0], py - lay.get('side_off', (0, 0))[1])
        if v == 'front':
            o = lay.get('front_off', (0, 0))
            return s.a.uv(img, s.front[0] + x - o[0], py + s.front[1] - s.gr - o[1])
        if v == 'back':
            return s.a.uv(img, s.back[0] - x - lay.get('back_off', 0), py + s.back[1] - s.gr)
        return s.a.uv(img, y + s.top[0] - lay.get('top_off', 0), s.top[1] + x)

    def quad(s, pts, uvs, smooth=1, bone=None):
        i = len(s.P)
        s.P += [tuple(p) for p in pts]
        s.U += list(uvs)
        s.B += [s.cur if bone is None else bone] * len(pts)
        for k in range(1, len(pts) - 1):
            s.T.append((i, i + k, i + k + 1))
            s.S.append(smooth)

    def face(s, pts, out, lay, smooth=1):
        P = [np.array(p, float) for p in pts]
        n = sum((np.cross(P[k] - P[0], P[k + 1] - P[0]) for k in range(1, len(P) - 1)), np.zeros(3))
        if np.linalg.norm(n) < 1e-6:
            return
        if n @ np.asarray(out) < 0:
            P, n = P[::-1], -n
        n = n / np.linalg.norm(n)
        if 'flat' in lay:                                      # 한 자리의 색만 쓴다: (그림, 가로, 세로, 크기)
            im, u, v, r = lay['flat']
            k = len(P)
            uv = [s.a.uv(im, u + r * math.cos(2 * math.pi * i / k), v + r * math.sin(2 * math.pi * i / k)) for i in range(k)]
        else:
            v = s.view(n, lay)
            uv = [s.uv(v, p, lay) for p in P]
        s.quad(P, uv, smooth)

    def ring(s, st, n, sx=1, up=2.2, low=2.2):
        A, B, cx, hx = st[:4]
        a, b = np.array([A[0], s.gr - A[1]], float), np.array([B[0], s.gr - B[1]], float)
        c, h = (a + b) / 2, (a - b) / 2
        out = []
        for k in range(n):
            t = 2 * math.pi * (k + .5) / n
            co, si = math.cos(t), math.sin(t)
            e = 2 / (up if si > 0 else low)
            u, w = math.copysign(abs(co) ** e, co), math.copysign(abs(si) ** e, si)
            q = c + h * w
            out.append((sx * (cx + hx * u), q[0], q[1]))
        return out

    def loft(s, sts, n=12, lay=None, caps=(1, 1), mirror=False, up=2.2, low=2.2, only=None, bone=None):
        """단면들을 잇는다. mirror = 반대쪽도 만든다. only = 둘레의 일부(칸 번호)만"""
        lay = lay or {}
        for sx in ((1, -1) if mirror else (1,)):
            old, s.cur = s.cur, (bone[0 if sx > 0 else 1] if isinstance(bone, tuple) else s.cur if bone is None else bone)
            R = [s.ring(st, n, sx, up, low) for st in sts]
            for a, b in zip(R, R[1:]):
                mid = (np.mean(a, 0) + np.mean(b, 0)) / 2
                for k in range(n):
                    if only is not None and k not in only:
                        continue
                    j = (k + 1) % n
                    q = [a[k], a[j], b[j], b[k]]
                    o = np.mean(q, 0) - mid
                    s.face(q, o, lay)
                    if only is not None:                       # 열린 껍질은 안쪽도 그린다
                        s.face([np.array(p) - o / max(np.linalg.norm(o), 1e-6) * 1.2 for p in q], -o, lay)
            for on, r, r2 in ((caps[0], R[0], R[1]), (caps[1], R[-1], R[-2])):
                if on:
                    s.face(r, np.mean(r, 0) - np.mean(r2, 0), lay)
            s.cur = old

    def spike(s, pts, rad, lay, n=5):
        """굽은 뿔(깃털, 귀): pts = (x, 가로, 세로)"""
        P = [np.array([p[0], p[1], s.gr - p[2]], float) for p in pts]
        R = []
        for i, p in enumerate(P):
            d = P[min(i + 1, len(P) - 1)] - P[max(i - 1, 0)]
            d /= np.linalg.norm(d)
            u = np.cross(d, (1, 0, 0) if abs(d[0]) < .8 else (0, 1, 0)); u /= np.linalg.norm(u)
            w = np.cross(d, u)
            R.append([p + rad[i] * (u * math.cos(2 * math.pi * k / n) + w * math.sin(2 * math.pi * k / n)) for k in range(n)])
        for a, b in zip(R, R[1:]):
            m = (np.mean(a, 0) + np.mean(b, 0)) / 2
            for k in range(n):
                q = [a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]]
                s.face(q, np.mean(q, 0) - m, lay)
        s.face(R[0], P[0] - P[1], lay)
        s.face(R[-1], P[-1] - P[-2], lay)

    def cloth(s, img, base, w, h, wave=.07, n=5):
        """깃발: base = 깃대 쪽 위 모서리 (x, 가로, 세로), 뒤로 w, 아래로 h. 양면"""
        x, y, z = base[0], base[1], s.gr - base[2]
        X, Y, W, H = s.a.at[img]
        col = [[(x + w * wave * math.sin(i / n * 5.2) * (i / n + .3), y + w * i / n, z - h * j - w * .05 * (i / n) ** 2) for j in (0, 1)] for i in range(n + 1)]
        for i in range(n):
            q = [col[i][0], col[i + 1][0], col[i + 1][1], col[i][1]]
            for sd in (1, -1):
                f = lambda t: t if sd > 0 else 1 - t           # 두 면 모두 글자가 바로 보이게
                uv = [s.a.uv(img, f(i / n) * W, 0), s.a.uv(img, f((i + 1) / n) * W, 0), s.a.uv(img, f((i + 1) / n) * W, H), s.a.uv(img, f(i / n) * W, H)]
                s.quad([np.add(p, (sd * .5, 0, 0)) for p in (q if sd < 0 else q[::-1])], uv if sd < 0 else uv[::-1], 0)

    def save(s, path, metre, mid):
        """metre = 1픽셀의 m, mid = 가운데가 될 옆그림 가로"""
        P = np.array(s.P, float)
        P[:, 1] -= mid
        P *= metre
        piv = np.array([b[2] for b in s.bones], float)
        piv[1:, 1] -= mid
        piv *= metre
        names = [b[0] for b in s.bones]
        np.savez_compressed(path, pos=P.astype('f4'), uv=np.array(s.U, 'f4'), tri=np.array(s.T, 'i4'), bone=np.array(s.B, 'i4'), smooth=np.array(s.S, 'i1'),
                            names=np.array(names), parent=np.array([names.index(b[1]) if b[1] else -1 for b in s.bones]), pivot=piv.astype('f4'))
        im = Image.fromarray(s.a.img)
        (im if s.a.size == 1024 else im.resize((1024, 1024), Image.LANCZOS)).save(str(path).replace('.npz', '.png'))   # 게임에 넣는 그림은 늘 1024
        print(Path(path).stem, '삼각형', len(s.T), '점', len(s.P), '크기 m', np.round(np.ptp(P, 0), 2), '뼈', len(names))


def views(name):
    out = {}
    for v in ('front', 'side', 'back', 'top'):
        out[v] = np.asarray(Image.open(ROOT / '자름' / f'{name}_{v}.png'))[:, :, :3].copy()
    return out


def degap(rgb, low=172, sat=14, size=7):
    """몸 안에 갇힌 바탕과 땅 그림자(넓고 고른 회백색)를 가까운 몸 색으로 메운다. 흰 털처럼 결이 있는 곳은 남는다"""
    from scipy import ndimage as nd
    a = rgb.astype(int); m = (a.min(2) > low) & (np.ptp(a, 2) < sat); m = nd.binary_dilation(nd.binary_opening(m, np.ones((size, size))), np.ones((5, 5)))
    if not m.any() or m.all(): return rgb
    i = nd.distance_transform_edt(m, return_distances=False, return_indices=True); return rgb[i[0], i[1]]


if __name__ == '__main__':
    import importlib
    (ROOT / '모델2').mkdir(exist_ok=True)
    for n in sys.argv[1:]:
        importlib.import_module('unit_' + n).make(ROOT / '모델2' / f'{n}.npz')
