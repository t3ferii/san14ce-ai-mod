"""위 벽력거(관도): 네 바퀴 투석 수레. 지렛대·돌 주머니·돌은 따로 움직인다. 수는 자름/byeokryeok_*.png에서 잰 픽셀이다."""
import numpy as np

from engine import Engine


def make(path):
    e = Engine('byeokryeok', (209, 429), (209, 429), 430, (0, 193), wheels=[(130, 377, 53), (392, 377, 53)], keep=True,
               paste=[('side', (340, 380, 165, 216), 'side', (340, 380, 250, 296), 0), ('side', (340, 380, 332, 345), 'side', (340, 380, 270, 283), 0), ('side', (340, 380, 345, 372), 'side', (340, 380, 250, 277), 0)]); c = e.c; L = dict(only=('side', 'front', 'back', 'top')); W = ('wood', 12, 12, 8); rope = {'flat': ('side', 185, 0, 0)}
    e.a.add('rope', np.full((16, 16, 3), (150, 126, 92), np.uint8)); rope = {'flat': ('rope', 8, 8, 4)}; e.a.add('stone', c.a.img[:0, :0] if 0 else e.v['side'][165:195, 455:485])
    e.bone('frame', (0, 230, 344)); e.bone('gun', (0, 230, 104), 'frame'); e.bone('wheel_f', (0, 130, 377)); e.bone('wheel_r', (0, 392, 377)); e.bone('sling', (0, 468, 32), 'gun'); e.bone('rocket', (0, 468, 182), 'sling'); e.bone('pull', (0, 48, 164), 'gun')
    for sx in (-1, 1):
        x = sorted((sx * 62, sx * 90)); e.prism('body', [(35, 342), (490, 342), (490, 379), (35, 379)], *x, **L); x = sorted((sx * 48, sx * 72))
        e.prism('frame', [(217, 76), (243, 76), (243, 344), (217, 344)], *x, **L); e.beam('frame', (222, 110), (148, 344), 24, *sorted((sx * 52, sx * 68)), only=('side',)); e.beam('frame', (238, 110), (322, 344), 24, *sorted((sx * 52, sx * 68)), only=('side',))
        e.prism('frame', [(164, 240), (300, 240), (303, 256), (160, 256)], *sorted((sx * 54, sx * 66)), only=('side',)); e.prism('frame', [(214, 90), (248, 90), (264, 150), (198, 150)], *sorted((sx * 46, sx * 74)), only=('side', 'front', 'back'))
    for y in (40, 210, 462): e.prism('body', [(y, 346), (y + 26, 346), (y + 26, 376), (y, 376)], -64, 64, flat=W)
    e.prism('frame', [(222, 95), (238, 95), (238, 111), (222, 111)], -80, 80, flat=W); e.prism('body', [(345, 308), (452, 308), (452, 344), (345, 344)], -52, 52, **L)
    ball = lambda b, x, y, p, r: e.tube(b, [((y - r * np.cos(t), p - max(r * np.sin(t), .5)), (y - r * np.cos(t), p + max(r * np.sin(t), .5)), x, max(r * np.sin(t), .5)) for t in np.linspace(0, np.pi, 6)], 8, lay={'flat': ('stone', 15, 15, 10)})
    for x in (-34, 0, 34):
        for y in (366, 398, 430): ball('body', x, y, 303, 16)
    for w, y in (('wheel_f', 130), ('wheel_r', 392)):
        e.wheel(w, y, 377, 53, (-106, 106), 9); e.prism('body', [(y - 6, 371), (y + 6, 371), (y + 6, 383), (y - 6, 383)], -112, 112, flat=W)
    e.beam('gun', (26, 169), (488, 23), 26, -14, 14, only=('side', 'top')); c.cur = e.b['pull']
    for sx in (-1, 1): c.spike([(sx * 5, 48, 160), (sx * 14, 58, 330)], (3.4, 3.4), rope, 5)
    c.cur = e.b['sling']
    for sx in (-1, 1):
        for y in (-20, 20): c.spike([(sx * 3, 468, 30), (sx * 24, 468 + y, 172)], (2.6, 2.6), rope, 4)
    e.tube('sling', [((440, 180), (496, 180), 0, 28), ((443, 194), (493, 194), 0, 25), ((452, 206), (484, 206), 0, 17), ((462, 212), (474, 212), 0, 7)], 10, lay={'flat': ('side', 468, 200, 6)}, caps=(0, 1)); ball('rocket', 0, 468, 182, 25)
    rows = [(366, 172, 209, 24), (342, 174, 207, 21), (318, 176, 206, 19), (302, 176, 206, 22), (294, 180, 202, 15), (289, 180, 201, 9), (281, 178, 201, 10), (274, 180, 200, 9), (268, 186, 195, 4)]
    legs = [(360, 178, 204, 9), (392, 180, 203, 8), (418, 180, 203, 8), (430, 173, 206, 9)]
    for i, X, dy in ((1, 165, 0), (2, -165, 0)):
        s = 1 if X > 0 else -1; e.crew(i, X, 372, rows, legs, [[(-s * 20, 190, 303, 8), (-s * 27, 184, 318, 7), (-s * 32, 174, 326, 5)], [(s * 20, 192, 303, 8), (s * 24, 194, 325, 7), (s * 23, 190, 346, 5)]], (191, 358), dy=dy, gap=10, bcx=45)
        c.cur = e.b[f'm{i}u']; c.spike([(X - s * 32, 174 + dy, 326), (s * 66, 205 + (50 if dy else 0), 172)], (2, 2), rope, 4); c.spike([(X - s * 32, 174 + dy, 326), (X - s * 34, 172 + dy, 385)], (2, 1.6), rope, 4)
        c.spike([(X, 188 + dy, 270), (X, 194 + dy, 260), (X, 202 + dy, 266)], (1.5, 4, .5), {'flat': ('front0', 374, 270, 1)}, 4)
    e.save(path, 6.4 / 420, 255)
