"""조선 대완구. 수는 자름/wangu_*.png에서 잰 픽셀이다."""
import numpy as np

from engine import Engine


def make(path):
    e = Engine('wangu', (285, 390), (285, 390), 388, (0, 267), wheels=[(118, 324, 64)], paste=[('side', (272, 322, 300, 525), 'side', (272, 322, 140, 260), 0)])
    e.a.add('iron', np.full((16, 16, 3), (66, 68, 74), np.uint8)); e.bone('gun', (0, 206, 186)); e.bone('wheel_f', (0, 118, 324)); e.bone('wheel_r', (0, 458, 324)); e.bone('rocket', (0, 100, 110), 'gun')
    for sx in (-1, 1):
        x0, x1 = sorted((sx * 84, sx * 116))
        e.prism('body', [(12, 274), (548, 274), (548, 322), (12, 322)], x0, x1); e.prism('body', [(134, 192), (276, 192), (300, 230), (344, 272), (84, 272), (112, 228)], x0, x1)
    for y in (24, 300, 500):
        e.prism('body', [(y, 280), (y + 34, 280), (y + 34, 316), (y, 316)], -90, 90, flat=('wood', 12, 12, 8))
    e.prism('body', [(360, 250), (480, 250), (480, 284), (360, 284)], -58, 58)
    for y in (118, 458):
        e.prism('body', [(y - 8, 316), (y + 8, 316), (y + 8, 332), (y - 8, 332)], -160, 160, flat=('wood', 12, 12, 8))
    e.wheel('wheel_f', 118, 324, 64, (-146, 146), 13); c = e.c
    n0 = len(c.P); e.wheel('wheel_r', 118, 324, 64, (-146, 146), 13)
    for k in range(n0, len(c.P)):
        x, y, z = c.P[k]; c.P[k] = (x, y + 340, z)
    # 포신: 옆그림의 두 가장자리를 따라 둥글게
    K = [((104, 14), (18, 150), 84), ((122, 24), (36, 160), 84), ((180, 62), (100, 200), 80), ((196, 70), (120, 208), 80), ((274, 116), (206, 240), 72), ((294, 150), (240, 250), 58), ((304, 190), (270, 246), 34), ((322, 208), (300, 232), 14)]
    lay = dict(only=('side', 'top'))
    e.tube('gun', [(a, b, 0, h) for a, b, h in K], 18, lay=lay, caps=(0, 1))
    A, B = np.array((104., 14.)), np.array((18., 150.)); m = (A + B) / 2; ax = np.array([-.845, -.534])
    P = lambda r, d, w: (tuple(m + (A - m) * r - ax * d), tuple(m + (B - m) * r - ax * d), 0, w)
    e.tube('gun', [P(1, 0, 84), P(.99, 3, 83), P(.74, 3, 62), P(.72, 60, 60)], 18, lay={'flat': ('side', 60, 60, 5)}, caps=(0, 0))
    # 안쪽 어둠과 포탄
    c.cur = e.b['gun']; R = [np.array(q) for q in c.ring(P(.72, 58, 60), 18)]; c.face(R, (0, ax[0], -ax[1]), {'flat': ('front', 230, 90, 4)})
    ring = lambda q: [np.array([p[0], p[1], p[2]]) for p in c.ring(q, 18)]
    for a, b in ((P(1, 0, 84), P(.74, 1, 62)),):
        u, v = ring(a), ring(b)
        for k in range(18):
            j = (k + 1) % 18; c.face([u[k], u[j], v[j], v[k]], (0, ax[0], -ax[1]), {'flat': ('front', 290, 26, 4)})
    u, v = ring(P(.74, 1, 62)), ring(P(.72, 58, 60)); mid = (np.mean(u, 0) + np.mean(v, 0)) / 2
    for k in range(18):
        j = (k + 1) % 18; q = [u[k], u[j], v[j], v[k]]; c.face(q, mid - np.mean(q, 0), {'flat': ('front', 230, 90, 4)})
    ball = lambda x, y, p, r, bone: e.tube(bone, [((y + r * np.cos(t), p - 0 - r * np.sin(t) if 0 else p), (y + r * np.cos(t), p), x, 1) for t in ()] or [((y - r * np.cos(t), p - max(r * np.sin(t), .5)), (y - r * np.cos(t), p + max(r * np.sin(t), .5)), x, max(r * np.sin(t), .5)) for t in np.linspace(0, np.pi, 8)], 10, lay={'flat': ('iron', 8, 8, 4)})
    ball(0, *(m - ax * 30), 40, 'rocket')
    for x, y in ((-28, 392), (28, 392), (-28, 446), (28, 446)):
        ball(x, y, 246, 27, 'body')
    e.prism('gun', [(192, 172), (220, 172), (232, 186), (220, 206), (192, 206), (180, 186)], -128, 128)
    c.cur = e.b['gun']; c.spike([(0, 210, 82), (0, 226, 66), (0, 262, 84), (0, 274, 100), (0, 266, 116)], (7, 8, 8, 8, 7), {'flat': ('side', 240, 76, 3)}, 6)
    rows = [(306, 398, 506, 44), (250, 412, 502, 38), (215, 408, 494, 32), (180, 404, 484, 36), (155, 410, 466, 36), (142, 408, 440, 20), (130, 396, 428, 17), (118, 384, 446, 34), (112, 386, 444, 32), (102, 398, 428, 20), (90, 404, 416, 6)]
    legs = [(290, 400, 460, 18), (330, 400, 444, 17), (360, 402, 430, 12), (374, 386, 430, 13), (386, 382, 432, 14)]
    for i, X in ((1, 196), (2, -196)):
        e.crew(i, X, 478, rows, legs, [[(sx * 34, 444, 160, 15), (sx * 40, 434, 200, 15), (sx * 34, 414, 228, 11), (sx * 26, 388, 236, 9)] for sx in (-1, 1)], (440, 290), dy=-60)
    e.save(path, 5.0 / 540, 280)
