"""말 탄 부대의 공통 틀. 개마무사에서 잰 단면을 부대마다 기준점(개마무사 픽셀 -> 그 그림의 픽셀)으로 늘여 쓴다.
부대마다 다른 것(투구 장식, 망토, 무기)은 unit_*.py에서 더한다. 뼈 이름과 순서는 모두 같아서 동작을 함께 쓴다."""
import numpy as np
from PIL import Image

from carve import ROOT, Atlas, Carve, views


def pw(pairs):
    a, b = zip(*sorted(pairs))

    def f(v):
        if v <= a[0]:
            return b[0] + (v - a[0])
        if v >= a[-1]:
            return b[-1] + (v - a[-1])
        return float(np.interp(v, a, b))
    return f


class Horse:
    """hx, hy = 말의 가로·세로 기준점, tx, ty = 기수 윗몸, lx, ly = 기수 다리. body = [(가로, 등, 배, 반폭)] 말 몸의 단면"""

    def __init__(s, name, front, back, ground, top, hx, hy, tx, ty, lx, ly, body, fill=None, chest=None, topfix=None, legx=31, atlas=1536, hand=None, toppaste=None, chestpaste=None, bodypaste=None):
        v = s.v = views(name)
        s.name, s.GR = name, ground
        s.hx, s.hy, s.tx, s.ty, s.lx, s.ly = map(pw, (hx, hy, tx, ty, lx, ly))
        a = s.a = Atlas(atlas)
        bd = v['side'].copy()
        for y0, y1, x0, x1, sx0, sx1 in fill or ():               # 기수가 가린 말 몸을 옆의 무늬로 메운다
            st = bd[y0:y1, sx0:sx1]; w = x1 - x0
            bd[y0:y1, x0:x1] = np.concatenate([st, st[:, ::-1]] * (w // st.shape[1] + 2), 1)[:, :w]
        for (y0, y1, x0, x1), (a0, a1, b0, b1) in bodypaste or ():   # 옆그림의 다른 자리를 늘여 붙인다
            bd[y0:y1, x0:x1] = np.asarray(Image.fromarray(v['side'][a0:a1, b0:b1]).resize((x1 - x0, y1 - y0), Image.LANCZOS))
        ch = v['front'].copy()
        for (y0, y1, x0, x1), (by, bx) in chest or ():            # 말 머리가 가린 가슴을 등의 무늬로 메운다
            ch[y0:y1, x0:x1] = v['back'][by:by + y1 - y0, bx:bx + x1 - x0][:, ::-1]
        if chestpaste:                                           # (가슴의 자리, 그림, 가져올 자리)
            (y0, y1, x0, x1), im, (a0, a1, b0, b1) = chestpaste
            ch[y0:y1, x0:x1] = np.asarray(Image.fromarray(v[im][a0:a1, b0:b1]).resize((x1 - x0, y1 - y0), Image.LANCZOS))
        tp = v['top'].copy()
        for (y0, y1, x0, x1), row in topfix or ():
            tp[y0:y1, x0:x1] = np.repeat(v['top'][row:row + 6, x0:x1], (y1 - y0) // 6 + 1, 0)[:y1 - y0]
        for (y0, y1, x0, x1), (a0, a1, b0, b1), flip in toppaste or ():
            q = v['top'][a0:a1, b0:b1]
            tp[y0:y1, x0:x1] = np.asarray(Image.fromarray(q[::-1] if flip else q).resize((x1 - x0, y1 - y0), Image.LANCZOS))
        a.add('side', v['side'])
        a.add('front', v['front']); a.add('back', v['back'])
        X = [b[0] for b in body]; s.bo = (int(min(X)) - 6, int(min(b[1] for b in body)) - 8)
        a.add('body', bd[s.bo[1]:int(max(b[2] for b in body)) + 8, s.bo[0]:int(max(X)) + 8]); a.add('top', tp)
        s.co = (front[0] - 60, int(s.ty(98)))
        a.add('chest', ch[s.co[1]:int(s.ty(232)), s.co[0]:s.co[0] + 120])
        a.add('wood', np.asarray(Image.open(ROOT / '질감' / 'wood_trim.png').convert('RGB').resize((24, 24))))
        c = s.c = Carve(a, front, back, ground, top)
        hx, hy, tx, ty = s.hx, s.hy, s.tx, s.ty
        B = c.bone; H = lambda x, y, z: (x, hx(y), hy(z)); T = lambda x, y, z: (x, tx(y), ty(z))
        s.b = dict(body=0)
        q = legx
        for n, at, par in (('neck', H(0, 165, 250), 'body'), ('tail', H(0, 440, 255), 'body'), ('seat', T(0, 280, 235), 'body'), ('rider', T(0, 280, 215), 'seat'), ('arm_r', T(-42, 285, 122), 'rider'), ('arm_l', T(42, 285, 122), 'rider'),
                           ('lance', hand or T(-38, 216, 200), 'arm_r'), ('flag', T(0, 336, 240), 'body'), ('fr', H(-q, 186, 370), 'body'), ('fl', H(q, 186, 370), 'body'), ('rr', H(-q, 412, 350), 'body'), ('rl', H(q, 412, 350), 'body'),
                           ('fr2', H(-q, 183, 445), 'fr'), ('fl2', H(q, 183, 445), 'fl'), ('rr2', H(-q, 434, 420), 'rr'), ('rl2', H(q, 434, 420), 'rl')):
            s.b[n] = B(n, at, par)
        s.body(body); s.legs(q); s.head()

    def L(s, m, py, y0, y1, cx, hx):
        fx, fy = (s.tx, s.ty) if m == 't' else (s.lx, s.ly)
        return ((fx(y1), fy(py)), (fx(y0), fy(py)), cx, hx)

    def body(s, K):
        s.nl = dict(top='top')
        s.c.loft([((p, t), (p, b), 0, h) for p, t, b, h in K], n=16, lay=dict(side='body', side_off=s.bo, top='top'), up=2.2, low=2.4)

    def legs(s, q):
        c, X, Y, b = s.c, s.hx, s.hy, s.b
        for off, u, lo, cx in ((0, 'fl', 'fl2', q), (9, 'fr', 'fr2', -q)):
            sh = lambda K: [((X(y1) + off, Y(p)), (X(y0) + off, Y(p)), cx, h) for p, y0, y1, h in K]
            lay = dict(side_off=(off, 0))
            c.loft(sh([(352, 154, 212, 21), (368, 158, 208, 20), (392, 164, 201, 17), (415, 168, 196, 13), (432, 170, 195, 13), (447, 172, 194, 11)]), n=8, lay=lay, bone=b[u])
            c.loft(sh([(440, 171, 194, 11), (456, 174, 194, 9), (482, 176, 194, 8.5), (494, 174, 197, 10), (503, 164, 194, 11), (524, 154, 187, 14)]), n=8, lay=lay, bone=b[lo])
        for off, u, lo, cx in ((0, 'rl', 'rl2', q + 1), (-22, 'rr', 'rr2', -q - 1)):
            sh = lambda K: [((X(y1) + off, Y(p)), (X(y0) + off, Y(p)), cx, h) for p, y0, y1, h in K]
            lay = dict(side_off=(off, 0))
            c.loft(sh([(325, 366, 443, 26), (345, 372, 443, 24), (372, 380, 443, 21), (395, 396, 441, 16), (412, 412, 445, 12), (424, 418, 445, 11)]), n=8, lay=lay, bone=b[u])
            c.loft(sh([(416, 414, 446, 11), (440, 421, 444, 9), (470, 425, 444, 8.5), (490, 423, 445, 10), (502, 416, 443, 11), (524, 406, 439, 14)]), n=8, lay=lay, bone=b[lo])
        m = lambda K: [((X(y0), Y(p0)), (X(y1), Y(p1)), 0, h) for (y0, p0), (y1, p1), h in K]
        c.loft(m([((444, 249), (438, 264), 9), ((468, 266), (447, 282), 14), ((480, 305), (450, 308), 16), ((484, 365), (448, 365), 16), ((483, 415), (456, 415), 11), ((481, 446), (472, 446), 3)]), n=8, bone=b['tail'])

    def head(s):
        c, X, Y = s.c, s.hx, s.hy
        c.cur = s.b['neck']
        m = lambda K: [((X(y0), Y(p0)), (X(y1), Y(p1)), 0, h) for (y0, p0), (y1, p1), h in K]
        c.loft(m([((90, 161), (100, 240), 17), ((120, 165), (107, 256), 21), ((150, 180), (114, 276), 28), ((180, 203), (118, 300), 38), ((212, 230), (124, 330), 48)]), n=12, up=1.7, lay=s.nl)
        c.loft(m([((14, 247), (24, 270), 9), ((20, 236), (38, 277), 14), ((33, 216), (54, 264), 15), ((46, 193), (72, 246), 20), ((60, 174), (88, 245), 25), ((74, 163), (99, 240), 22), ((92, 161), (106, 226), 17)]), n=12, up=2.6)
        for sx in (1, -1):
            c.spike([(sx * 13, X(80), Y(178)), (sx * 16, X(73), Y(164)), (sx * 17, X(65), Y(147))], (8, 7, 1), {'flat': ('side', X(74), Y(165), 4)}, 5)
        c.cur = 0

    def saddle(s, front=(219, 238), back=(300, 326), rear=True):
        c = s.c; c.cur = 0; L = s.L
        c.loft([L('t', 248, front[0], front[1], 0, 34), L('t', 222, front[0] + 2, front[1] - 4, 0, 26), L('t', 209, front[0] + 3, front[1] - 6, 0, 15)], n=8, lay=dict(only=('side',)))
        if rear:
            c.loft([L('t', 250, back[0], back[1], 0, 42), L('t', 230, back[0] + 8, back[1] + 1, 0, 36), L('t', 214, back[0] + 18, back[1] + 1, 0, 22)], n=10, lay=dict(only=('side', 'back')))

    def thighs(s):
        c, L = s.c, s.L; c.cur = s.b['seat']
        l = lambda *a: L('l', *a)
        c.loft([l(203, 246, 312, 20, 24), l(222, 238, 308, 42, 26), l(248, 226, 296, 66, 24), l(270, 219, 286, 80, 19), l(281, 224, 276, 86, 13)], n=10, mirror=True, caps=(0, 1))
        c.loft([l(268, 222, 264, 82, 14), l(290, 222, 268, 85, 16), l(304, 230, 266, 86, 13), l(330, 236, 264, 86, 11), l(350, 240, 266, 87, 11)], n=8, mirror=True)
        c.loft([l(345, 240, 268, 88, 11), l(357, 228, 270, 89, 12), l(372, 217, 270, 90, 12)], n=8, mirror=True)

    def torso(s, w=1, hood=True, face=True, neck=True):
        c = s.c; c.cur = s.b['rider']; l = lambda py, y0, y1, cx, h: s.L('t', py, y0, y1, cx, h * w)
        CH = dict(front='chest', front_off=(s.co[0], s.co[1]), only=('front', 'back'))
        c.loft([l(216, 246, 316, 0, 41), l(196, 249, 313, 0, 38), l(180, 247, 315, 0, 40), l(155, 245, 317, 0, 44), l(132, 249, 317, 0, 44), l(118, 254, 312, 0, 38), l(110, 262, 304, 0, 26)], n=16, lay=CH)
        if neck:
            c.loft([l(126, 256, 304, 0, 27), l(112, 253, 306, 0, 29), l(101, 253, 304, 0, 27)], n=12, caps=(0, 0), lay=dict(only=('front', 'side', 'back')))
        if face:
            c.loft([l(108, 262, 292, 0, 13), l(100, 254, 294, 0, 15), l(88, 252, 296, 0, 18), l(74, 255, 297, 0, 20)], n=12, lay=dict(only=('front', 'side')))
        if hood:
            c.loft([l(112, 262, 307, 0, 31), l(94, 260, 303, 0, 26), l(74, 254, 300, 0, 23.5)], n=14, caps=(0, 0), only=[k for k in range(14) if k not in (8, 9, 10, 11, 12)], lay=dict(only=('side', 'back')))

    def dome(s, w=1):
        c = s.c; c.cur = s.b['rider']; l = lambda py, y0, y1, h: s.L('t', py, y0, y1, 0, h * w)
        c.loft([l(80, 252, 301, 24.5), l(68, 253, 300, 23.5), l(58, 257, 298, 20.5), l(49, 265, 293, 14), l(43, 274, 286, 6)], n=14, lay=dict(only=('front', 'side', 'back')))

    def arm(s, sx, w=1, fore=None):
        """고삐를 쥔 팔. fore = 팔뚝의 뼈(팔꿈치가 굽는 부대)"""
        c = s.c; c.cur = s.b['arm_l' if sx > 0 else 'arm_r']; tx, ty = s.tx, s.ty
        l = lambda py, y0, y1, cx, h: s.L('t', py, y0, y1, sx * cx * w, h)
        m = lambda K: [((tx(a), ty(b)), (tx(d), ty(e)), sx * cx * w, h) for (a, b), (d, e), cx, h in K]
        c.loft([l(107, 270, 308, 34, 13), l(116, 262, 313, 45, 19), l(138, 258, 315, 57, 18), l(162, 257, 311, 66, 17)], n=10, lay=dict(only=('side', 'front', 'back')))
        c.loft([l(152, 263, 304, 60, 14), l(175, 256, 302, 64, 14), l(192, 254, 292, 64, 13), l(203, 258, 280, 62, 8)], n=8)
        c.cur = s.b[fore] if fore else c.cur
        c.loft(m([((282, 178), (278, 204), 64, 12), ((262, 174), (264, 206), 60, 12), ((245, 180), (248, 206), 51, 10), ((227, 187), (229, 207), 42, 8)]), n=8)
        c.loft(m([((230, 188), (231, 208), 42, 7), ((218, 189), (219, 212), 38, 9), ((206, 193), (207, 211), 35, 7)]), n=7, lay=dict(only=('side',)))

    def limb(s, bone, K, n=8, only=('side',), **lay):
        """제 그림에서 잰 팔: K = [(앞뒤, 높이, x, 두께)] 옆그림에서 본 뼈대"""
        c = s.c; c.cur = s.b[bone]; R = []
        for i, (y, p, x, r) in enumerate(K):
            a, b = K[max(i - 1, 0)], K[min(i + 1, len(K) - 1)]
            d = np.array([b[0] - a[0], b[1] - a[1]], float); d /= max(np.linalg.norm(d), 1e-6)
            R.append(((y + d[1] * r, p - d[0] * r), (y - d[1] * r, p + d[0] * r), x, r))
        c.loft(R, n=n, lay=dict(only=only, **lay))

    def bow(s, x, pts, string, hand, arrow, steel, tone=None):
        """왼손의 활과 시위, 오른손의 화살(모두 옆그림의 픽셀)"""
        c = s.c; c.cur = s.b['arm_l']
        n = len(pts)
        c.spike([(x, *p) for p in pts], [1.6 + 3.2 * np.sin(np.pi * k / (n - 1)) for k in range(n)], tone or dict(only=('side',)), 6)
        for q in string:
            c.spike([(x, *q), hand], (.9, .9), {'flat': ('wood', 12, 12, 4)}, 3)
        c.cur = s.b['lance']
        c.spike([(hand[0], hand[1] + 6, hand[2]), (x, *arrow)], (1.6, 1.6), {'flat': ('wood', 12, 12, 8)}, 4)
        c.spike([(x, arrow[0] + 2, arrow[1]), (x, arrow[0] - 4, arrow[1]), (x, arrow[0] - 20, arrow[1])], (1.6, 5, .4), {'flat': ('side', *steel, 3)}, 4)

    def lance(s, tip, steel, tuft=None, long=290, blade=(7.5, 62)):
        """오른손의 긴 무기. steel, tuft = 색을 가져올 옆그림의 자리"""
        c = s.c; c.cur = s.b['lance']
        g = np.array([-38, s.tx(216), s.ty(200)]); d = np.array([-.10, -.52, -.85]); d /= np.linalg.norm(d)
        at = lambda t: tuple(g + d * t)
        c.spike([at(-150), at(60), at(long)], (3.2, 3.2, 3), {'flat': ('wood', 12, 12, 8)}, 6)
        r, ln = blade
        c.spike([at(long - 4), at(long + 10), at(long + ln * .5), at(long + ln + 10)], (3, r, r * .93, .5), {'flat': ('side', *steel, 4)}, 4)
        if tuft:
            c.spike([at(long - 6), at(long - 14), at(long - 28)], (3, 8, 5), {'flat': ('side', *tuft, 4)}, 6)

    def save(s, path, metre=4.95 / 513, mid=270):
        s.c.save(path, metre, mid)
