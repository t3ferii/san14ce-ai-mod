"""황건 역사: 노란 두건과 부적, 염주를 건 거한, 쇠못 박은 큰 몽둥이. 수는 자름/hwanggeon_*.png에서 잰 픽셀이다."""
import math

import numpy as np

from man import Man


def make(path):
    f = Man('hwanggeon', 158, 160, hip=(66, 290), belt=(63, 205), neck=(66, 84), shoulder=(94, 118), elbow=(66, 178), hand=(31, 244), legx=40, knee=(68, 372), army=(72, 68, 56),
            side={14: (58, 84), 20: (48, 90), 34: (38, 97), 50: (36, 97), 68: (35, 94), 82: (38, 92), 92: (36, 106), 108: (24, 110), 150: (20, 110), 200: (18, 108)})
    f.pair('leg', (298, 318, 342, 360, 376), top=275); f.pair('shin', (366, 380, 402, 422, 430)); f.pair('shin', (428, 440, 452))
    f.slab('body', (292, 275, 260, 240, 222, 200)); f.slab('torso', (218, 200, 180, 160, 140, 120, 104, 94, 86), wide={86: 28, 94: 46, 104: 60, 120: 64, 140: 60, 160: 55, 180: 53, 200: 53})
    f.slab('head', (92, 82, 72, 58, 44), n=14, wide={44: 25, 58: 24, 72: 22, 92: 24}, only=('front', 'side')); f.slab('head', (56, 46, 34, 22, 15), n=14, only=('front', 'side', 'back'))
    f.arm((-.12, .1, .35, .6, .85, 1.08), (-.08, .2, .45, .7, .85, 1.0, 1.18), rs={-.12: 20, .1: 29, .35: 29}, rmax=30)
    c = f.c; c.cur = f.b['head']; yel = {'flat': ('back', 160, 40, 6)}
    c.spike([(0, 92, 44), (0, 102, 48), (0, 106, 54)], (4, 8, 4), yel, 6)
    for sx in (-1, 1): c.spike([(0, 98, 48), (sx * 9, 108, 74), (sx * 16, 114, 102), (sx * 18, 116, 120)], (4, 8, 9, 1), yel, 4)
    c.cur = f.b['torso']                                        # 염주
    for k in range(18):
        t = 2 * math.pi * k / 18; x, y, p = 35 * math.sin(t), 62 - 42 * math.cos(t), 96 + 26 * math.cos(t); c.spike([(x, y, p + 5), (x, y, p), (x, y, p - 5)], (2.5, 6, 2.5), {'flat': ('front', 130, 95, 2)}, 5)
    g = f.R3[2]; f.a.add('iron', np.full((16, 16, 3), (72, 72, 76), np.uint8)); f.a.add('club', np.asarray(__import__('PIL.Image').Image.open(__import__('carve').ROOT / '질감' / 'wood_trim.png').convert('RGB').resize((64, 64))))
    d = np.array((0, -.06, -1.)); f.pole('weapon', g, d, [((-34, -28, 20, 90, 170, 182), (7, 5, 6, 12, 18, 12), ('club', 32, 32, 26), 9), ((96, 100, 108, 112), (13, 14.5, 15, 14), ('iron', 8, 8, 4), 9), ((150, 154, 162, 166), (17, 18.5, 19, 18), ('iron', 8, 8, 4), 9)])
    for q, r in ((122, 14), (138, 16), (174, 16)):
        for k in range(6):
            t = 2 * math.pi * k / 6 + q; o = g + d * q; e = np.array((math.cos(t), math.sin(t), 0)); c.spike([tuple(o + e * r * .8), tuple(o + e * (r + 9))], (3.5, .4), {'flat': ('iron', 8, 8, 4)}, 4)
    f.save(path, 4.9, 15)
