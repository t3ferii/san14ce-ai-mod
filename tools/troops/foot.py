"""보병 한 사람의 공통 틀. 원화의 한 사람을 골라 단면으로 깎는다. 수는 모두 옆그림의 픽셀(앞이 왼쪽), 폭은 앞그림에서 잰다.
뼈: body(발밑) > torso > head, arm > fore > weapon/shield, leg > shin"""
import numpy as np
from PIL import Image

from carve import ROOT, Atlas, Carve, views


class Foot:
    def __init__(s, name, front, back, ground, mid, hip, belt, neck, shoulder, elbow, hand, legx, knee, paste=None, skin=None, elbow_l=None, hand_l=None, shoulder_l=None, atlas=1536, extra=None):
        """hip..knee = (가로, 세로), shoulder/elbow/hand = (x, 가로, 세로)는 오른팔(-x)"""
        v = s.v = views(name); s.name, s.mid = name, mid
        for dst, (y0, y1, x0, x1), im, (a0, a1, b0, b1), flip in paste or ():
            q = views(name)[im][a0:a1, b0:b1]; q = q[:, ::-1] if flip else q
            v[dst][y0:y1, x0:x1] = np.asarray(Image.fromarray(q.copy()).resize((x1 - x0, y1 - y0), Image.LANCZOS))
        a = s.a = Atlas(atlas)
        for k in ('side', 'front', 'back', 'top'):
            a.add(k, v[k])
        for k, (im, (y0, y1, x0, x1)) in (extra or {}).items():
            a.add(k, views(name)[im][y0:y1, x0:x1])
        a.add('wood', np.asarray(Image.open(ROOT / '질감' / 'wood_trim.png').convert('RGB').resize((24, 24))))
        c = s.c = Carve(a, front, back, ground, (0, v['top'].shape[0] / 2)); s.GR = ground
        B = c.bone; q = lambda p, sx: (sx * abs(p[0]), p[1], p[2]); s.b = dict(body=0)
        L = [shoulder_l or shoulder, elbow_l or elbow, hand_l or hand]
        s.R3, s.L3 = [np.array(p, float) for p in (shoulder, elbow, hand)], [np.array(p, float) for p in L]
        lf = lambda p, given: (p[0] if given else -p[0], p[1], p[2])
        L = [lf(L[0], shoulder_l), lf(L[1], elbow_l), lf(L[2], hand_l)]
        for n, at, par in (('torso', (0, *belt), 'body'), ('head', (0, *neck), 'torso'), ('arm_r', shoulder, 'torso'), ('arm_l', L[0], 'torso'), ('fore_r', elbow, 'arm_r'), ('fore_l', L[1], 'arm_l'), ('weapon', hand, 'fore_r'), ('shield', L[2], 'fore_l'),
                           ('leg_r', (-legx, *hip), 'body'), ('leg_l', (legx, *hip), 'body'), ('shin_r', (-legx, *knee), 'leg_r'), ('shin_l', (legx, *knee), 'leg_l')):
            s.b[n] = B(n, at, par)

    def rows(s, bone, K, n=14, only=('front', 'side', 'back'), up=2.2, caps=(1, 1), cx=0, **lay):
        """누운 단면: K = [(높이, 앞, 뒤, 반폭)]"""
        s.c.cur = s.b[bone]
        s.c.loft([((y1, p), (y0, p), cx, h) for p, y0, y1, h in K], n=n, up=up, low=up, caps=caps, lay=dict(only=only, **lay))

    def legs(s, x, thigh, shin, foot):
        for sx, a, b in ((1, 'leg_l', 'shin_l'), (-1, 'leg_r', 'shin_r')):
            s.rows(a, thigh, 9, ('side',), cx=sx * x); s.rows(b, shin, 8, ('side',), cx=sx * x); s.rows(b, foot, 8, ('side',), cx=sx * x)

    def limb(s, bone, K, n=8, only=('side',), **lay):
        """K = [(x, 가로, 높이, 두께)]"""
        c = s.c; c.cur = s.b[bone]; R = []
        for i, (x, y, p, r) in enumerate(K):
            a, b = K[max(i - 1, 0)], K[min(i + 1, len(K) - 1)]
            d = np.array([b[1] - a[1], b[2] - a[2]], float); d /= max(np.linalg.norm(d), 1e-6)
            R.append(((y + d[1] * r, p - d[0] * r), (y - d[1] * r, p + d[0] * r), x, r))
        c.loft(R, n=n, lay=dict(only=only, **lay))

    def pole(s, bone, at, d, parts):
        """막대기꼴: parts = [(거리, 반지름)...], 색"""
        c = s.c; c.cur = s.b[bone]; g = np.array(at, float); d = np.array(d, float); d /= np.linalg.norm(d)
        for ts, rs, col, n in parts:
            c.spike([tuple(g + d * t) for t in ts], rs, {'flat': col}, n)

    def save(s, path, tall, top):
        s.c.save(path, tall / (s.GR - top), s.mid)
