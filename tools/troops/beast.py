"""짐승과 조련사: 조련사는 man.py로 깎아 옆으로 옮기고, 짐승은 옆그림의 줄을 재어 깎는다. 둘 사이의 사슬은 두 마디 뼈로 잇는다(motion.keeper)."""
import numpy as np
from PIL import Image

from engine import Engine
from man import Man
from motion import elbow


class Pair(Man):
    tube, strip = Engine.tube, Engine.strip

    def aside(s, X, Y):
        """지금까지 만든 사람을 (X, Y)만큼 옮긴다(무늬는 이미 입혔으므로 그대로다)"""
        c = s.c; c.P = [(x + X, y + Y, z) for x, y, z in c.P]; c.bones[1:] = [(n, q, (v[0] + X, v[1] + Y, v[2])) for n, q, v in c.bones[1:]]
        s.hand = np.array((s.L3[2][0] + X, s.L3[2][1] + Y, s.GR - s.L3[2][2])); s.n0 = len(c.P), len(c.bones)

    def lay_top(s, k, head, side):
        """위 그림(머리가 아래)을 눕히고 길이를 옆그림에 맞춘다. head = 눕힌 그림에서 코끝, side = 옆그림에서 코끝. 돌려주는 것 = 어긋남"""
        q = np.rot90(s.v['top'], -1); q = np.asarray(Image.fromarray(q.copy()).resize((int(q.shape[1] * k), q.shape[0]), Image.LANCZOS)); s.a.add('top', q); return head * k - side

    def bone(s, n, at, par='body'):
        s.b[n] = s.c.bone(n, at, par)

    def beast(s, X, cx, bcx, top, mid, neck, tail, tail2, legs):
        """짐승 뼈. cx/bcx = 앞/뒤 그림의 가운데, top = 위 그림을 눕힌 (어긋남, 가운데 줄), legs = {f/r: (x, 엉덩이, 무릎)}"""
        c = s.c; s.X = X; c.front, c.back, c.top = (cx, c.front[1]), (bcx, c.back[1]), top
        s.bone('tbody', (0, mid, s.GR)); s.bone('tneck', (0, *neck), 'tbody'); s.bone('ttail', (0, *tail), 'tbody'); s.bone('ttail2', (0, *tail2), 'ttail')
        for k, (x, a, b) in legs.items():
            for sx, q in ((-1, 'r'), (1, 'l')):
                s.bone(f't{k}{q}', (sx * x, *a), 'tbody'); s.bone(f't{k}{q}2', (sx * x, *b), f't{k}{q}')

    def limbs(s, k, x, up, low):
        R = lambda K, sx: [((b, p), (a, p), sx * x, h) for p, a, b, h in K]
        for sx, q in ((-1, 'r'), (1, 'l')):
            s.tube(f't{k}{q}', R(up, sx), 9, lay=dict(only=('side',))); s.tube(f't{k}{q}2', R(low, sx), 9, lay=dict(only=('side',)))

    def chain(s, collar, flat, slack=1.22, r=3.4):
        """짐승을 제자리로 옮기고 손과 목걸이를 사슬로 잇는다"""
        c = s.c; n, m = s.n0; c.P[n:] = [(x + s.X, y, z) for x, y, z in c.P[n:]]; c.bones[m:] = [(a, q, (v[0] + s.X, v[1], v[2])) for a, q, v in c.bones[m:]]
        C = np.array((collar[0] + s.X, collar[1], s.GR - collar[2])); E = elbow(s.hand, C, slack * np.linalg.norm(C - s.hand)); px = lambda v: (v[0], v[1], s.GR - v[2])
        s.bone('ring', px(C), 'tneck'); s.bone('ch1', px(s.hand)); s.bone('ch2', px(C)); s.bone('ch3', px(E), 'ch1')        # ch3 = 마디 자리의 표시(그림 없음)
        for b, A in (('ch1', s.hand), ('ch2', C)):
            c.cur = s.b[b]; L = np.linalg.norm(E - A); k = max(int(L / 9), 3)
            for i in range(k):
                a, e = A + (E - A) * (i / k), A + (E - A) * ((i + 1.15) / k); c.spike([px(a), px((a + e) / 2), px(e)], (1.2, r if i % 2 else r * .75, 1.2), flat, 4)
