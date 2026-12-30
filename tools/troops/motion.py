"""부대의 네 동작. 번호와 길이, 움직임의 크기는 원작 병사를 따른다(1초 60장):
0 서 있기 81, 1 달리기 38(창을 앞으로 겨눔), 2 공격 100(0.4쯤에 몸을 깊이 던져 찌름), 3 무너짐 85(사람과 창이 튕겨 나가 떨어짐).
돌려주는 것: {뼈: (도는 각 x, y, z 도, 옮김 x, y, z m)}. t = 0..1. x축 +는 앞(-Y)을 숙이는 쪽이다. '뼈@'는 부모가 아니라 땅에서 본 자리다."""
import math

import numpy as np

FRAMES = {0: 81, 1: 38, 2: 100, 3: 85}
NAMES = {0: '서 있기', 1: '달리기', 2: '공격', 3: '무너짐'}
sin, cos, pi = math.sin, math.cos, math.pi


def ease(a, b, t):
    t = min(max((t - a) / (b - a), 0), 1)
    return t * t * (3 - 2 * t)


def track(*times):
    """때를 정해 두고 값만 적는 길: K(t)(v0, v1, ...)"""
    def at(t):
        def f(*v):
            for a, b, x, y in zip(times, times[1:], v, v[1:]):
                if t <= b:
                    return x + (y - x) * ease(a, b, t)
            return v[-1]
        return f
    return at


def rot(x=0, y=0, z=0):
    a, b, c = (math.radians(v) for v in (x, y, z))
    X = np.array([[1, 0, 0], [0, cos(a), -sin(a)], [0, sin(a), cos(a)]])
    Y = np.array([[cos(b), 0, sin(b)], [0, 1, 0], [-sin(b), 0, cos(b)]])
    Z = np.array([[cos(c), -sin(c), 0], [sin(c), cos(c), 0], [0, 0, 1]])
    return Z @ Y @ X


def euler(R):
    b = math.asin(max(-1, min(1, -R[2, 0])))
    return tuple(math.degrees(v) for v in (math.atan2(R[2, 1], R[2, 2]), b, math.atan2(R[1, 0], R[0, 0])))


def solve(p, sk):
    """'뼈@' = 땅에서 본 (각, 뼈 뿌리의 자리)를 부모에서 본 값으로 바꾼다. sk = {뼈: (부모, 뿌리)} 부모가 먼저"""
    W, out = {}, {}
    for n, (par, piv) in sk.items():
        Rp, Tp = W[par] if par else (np.eye(3), np.zeros(3))
        rest = Rp @ piv + Tp                                   # 안 움직였을 때의 뿌리
        if n + '@' in p:
            v = p[n + '@']
            R, at = rot(*v[:3]), np.array(v[3:], float)
            out[n] = (*euler(Rp.T @ R), *(Rp.T @ (at - rest)))
        else:
            v = p.get(n, (0,) * 6)
            R, at = Rp @ rot(*v[:3]), rest + Rp @ np.array(v[3:], float)
            out[n] = tuple(v)
        W[n] = (R, at - R @ piv)
    return out, W


def about(phi, y, z):
    """(y, z)를 축으로 phi만큼 앞뒤로 기울일 때 몸 전체가 옮겨 가는 거리"""
    p = np.array([0, y, z])
    d = p - rot(phi) @ p
    return d[1], d[2]


def lancer(m, t, sk):
    a, hip, sho = 2 * pi * t, sk['rr'][1], sk['fr'][1]
    if m == 0:                      # 말이 고개를 젓고 앞발로 땅을 긁는다. 기수는 창을 고쳐 잡는다
        paw = max(0, sin(2 * a)) * (t < .5)
        return dict(body=(0, 0, 0, 0, 0, .02 * sin(a)), seat=(0, 0, 0, 0, 0, .01 * sin(a + 1)), rider=(2.5 * sin(a), 0, 5 * sin(a), 0, 0, 0), neck=(7 * sin(a) + 4 * sin(2 * a), 0, 7 * sin(a + .6), 0, 0, 0),
                    tail=(3 * sin(2 * a), 0, 20 * sin(a), 0, 0, 0), arm_r=(-5 * sin(a), 0, 0, 0, 0, 0), lance=(4 * sin(a + .5), 0, 0, 0, 0, 0), flag=(1.5 * sin(a), 0, 14 * sin(a), 0, 0, 0),
                    fr=(-26 * paw, 0, 0, 0, 0, 0), fr2=(62 * paw, 0, 0, 0, 0, 0))
    if m == 1:                      # 네발 달리기: 뒷발이 차고 앞발이 뻗는다. 창은 앞으로 겨눈다
        phi = 7 * sin(a)
        dy, dz = about(phi, 0, 1.9)
        o = dict(body=(phi, 0, 0, 0, dy, dz + .13 + .15 * sin(a + 1.9)), seat=(-phi * .6, 0, 0, 0, 0, .09 * sin(a + 1.2) + .05), rider=(13 + 5 * sin(a + .8), 0, 0, 0, 0, 0),
                 neck=(-phi * .4 + 11 * sin(a + 2.6) + 6, 0, 0, 0, 0, 0), tail=(-38 + 14 * sin(a + .8), 0, 9 * sin(a), 0, 0, 0), arm_r=(20 + 6 * sin(a + 1), 0, 0, 0, 0, 0),
                 arm_l=(9 * sin(a + 2.6), 0, 0, 0, 0, 0), flag=(-9 + 4 * sin(a), 0, 13 * sin(2 * a), 0, 0, 0))
        o['lance'] = (46 - phi * .4 - o['rider'][0] - o['arm_r'][0], 0, 0, 0, 0, 0)
        for k, ph, front in (('fr', 0, 1), ('fl', .11, 1), ('rr', .52, 0), ('rl', .62, 0)):
            q = 2 * pi * (t + ph)
            o[k] = ((-46 if front else -40) * sin(q) + (-4 if front else 4), 0, 0, 0, 0, 0)
            o[k + '2'] = ((88 if front else -52) * max(0, cos(q)) ** 1.3 + (3 if front else -4), 0, 0, 0, 0, 0)
        return o
    if m == 2:                      # 앞발을 들고 일어섰다가 뛰어들며 창을 깊이 찌른다
        K = track(0, .17, .28, .41, .55, .78, 1)(t)
        phi = K(0, -27, -31, 7, 5, 0, 0)
        dy, dz = about(phi, hip[1], hip[2])
        lean, arm = K(0, 12, 8, 27, 25, 5, 0), K(0, 46, 52, -34, -30, 6, 0)
        go = K(0, .25, .15, -1.75, -1.65, -.45, 0)
        point = K(0, 44, 40, 55, 55, 30, 0)                     # 창끝이 땅에서 본 각(58 = 눕힘)
        o = dict(body=(phi, 0, 0, 0, dy + go, dz - .05 * K(0, 1, 1, 3, 3, 0, 0)), rider=(lean, 0, K(0, -16, -20, 16, 13, 0, 0), 0, 0, 0), arm_r=(arm, 0, 0, 0, 0, 0), lance=(point - phi - lean - arm, 0, 0, 0, K(0, .1, .15, -.25, -.2, 0, 0), 0),
                 arm_l=(K(0, -30, -34, 24, 20, 0, 0), 0, 0, 0, 0, 0), neck=(K(0, 14, -10, 16, 10, -4, 0), 0, 0, 0, 0, 0), tail=(K(0, 10, 18, -42, -20, 0, 0), 0, 0, 0, 0, 0), flag=(K(0, 10, 12, -16, 6, -3, 0), 0, K(0, 12, -10, 20, -14, 8, 0), 0, 0, 0))
        kick = 13 * sin(t * 60) * K(0, 1, 1, 0, 0, 0, 0)
        for k, f, s in (('fr', 1, 1), ('fl', .8, -1)):
            o[k] = (K(0, -52 * f, -58 * f, -40 * f, -26 * f, 8, 0) + s * kick, 0, 0, 0, 0, 0); o[k + '2'] = (K(0, 98, 84, 18, 26 * f, 20, 0) + s * kick, 0, 0, 0, 0, 0)
        for k, f in (('rr', 1), ('rl', .75)):
            o[k] = (-phi + K(0, -8, -10, 40 * f, 30 * f, -14, 0), 0, 0, 0, 0, 0); o[k + '2'] = (K(0, 10, 10, -6, -4, -22, 0), 0, 0, 0, 0, 0)
        return o
    # 무너짐: 말이 놀라 앞발을 들었다가 주저앉는다(뒤집히지 않는다). 기수와 창은 튕겨 나가 땅에 떨어진다
    K = track(0, .14, .40, .62, .78, 1)(t)
    phi = K(0, -22, 15, 5, 3, 3)
    dy, dz = about(phi, hip[1], hip[2])
    o = dict(body=(phi, K(0, 0, -3, -9, -10, -10), 0, 0, dy - .25 * ease(.14, .5, t), dz + K(0, 0, -.55, -1.24, -1.30, -1.30)), neck=(K(0, -18, 30, 38, 46, 46), 0, K(0, 0, 6, 16, 18, 18), 0, 0, 0), tail=(K(0, -30, 10, 22, 26, 26), 0, 0, 0, 0, 0),
             flag=(K(0, 8, -20, -66, -84, -82), K(0, 0, 10, 24, 28, 28), K(0, 12, -20, 10, 0, 0), 0, 0, 0))
    for k, f in (('fr', 1), ('fl', .85)):
        o[k] = (K(0, -55 * f, -34, -58, -62, -62), 0, 0, 0, 0, 0); o[k + '2'] = (K(0, 80, 110, 136, 140, 140), 0, 0, 0, 0, 0)
    for k, f in (('rr', 1), ('rl', .85)):
        o[k] = (K(0, 22, -20, -62 * f, -68 * f, -68 * f), 0, 0, 0, 0, 0); o[k + '2'] = (K(0, 0, 10, 70, 78, 78), 0, 0, 0, 0, 0)
    u, w = ease(.10, .70, t) * .35 + .65 * min(max((t - .10) / .55, 0), 1), ease(.62, .80, t)
    s0 = sk['seat'][1]
    end = np.array([1.75, 1.0, .26])
    at = s0 + (end - s0) * u + np.array([0, 0, 4 * 1.25 * u * (1 - u) + .07 * sin(pi * w)])
    if t > .10:
        o['seat@'] = (-88 * u, 14 * sin(pi * u), -38 * u, *at)
    o['rider'] = (K(0, -14, -22, -4, 0, 0), 0, 0, 0, 0, 0)
    o['arm_r'], o['arm_l'] = (K(0, -50, -110, -140, -150, -150), 0, 0, 0, 0, 0), (K(0, -40, -80, -60, -40, -40), 0, 0, 0, 0, 0)
    if t > .14:                     # 창은 손을 떠나 돌며 앞으로 떨어진다
        q = min((t - .14) / .56, 1)
        g0 = np.array([-.6, -.45, 3.5]); g1 = np.array([-1.55, -.9, .06])
        o['lance@'] = (58 * ease(0, .8, q), 0, -64 * q, *(g0 + (g1 - g0) * q + np.array([0, 0, 4 * 1.0 * q * (1 - q)])))
    return o


def archer(m, t, sk):
    """말 위의 활잡이: 두 팔이 같은 각으로 돌아야 시위가 어긋나지 않는다"""
    a = 2 * pi * t
    o = lancer(m if m != 2 else 0, t if m != 2 else 0, sk)
    if m == 0:
        d = 26 + 3 * sin(a)
        o['arm_l'] = o['arm_r'] = (d, 0, 0, 0, 0, 0); o['lance'] = (0,) * 6
    elif m == 1:
        o['arm_l'] = o['arm_r'] = (14 + 3 * sin(a + 1) - o['rider'][0] * .5, 0, 0, 0, 0, 0); o['lance'] = (0,) * 6
    elif m == 2:                    # 활을 들어 겨누고 쏜다. 화살은 날아갔다가 새 화살이 손에 돌아온다
        K = track(0, .22, .40, .44, .60, .82, 1)(t)
        d = K(26, -12, -14, -20, -8, 14, 26)
        o['rider'] = (K(0, -7, -9, 3, 0, 0, 0), 0, K(0, -6, -8, 7, 4, 0, 0), 0, 0, 0)
        o['arm_l'] = (d, 0, 0, 0, 0, 0)
        o['arm_r'] = (d, 0, K(0, 0, 0, -28, -18, 0, 0), 0, 0, 0)
        if .40 < t <= .52:
            o['lance'] = (0, 0, 0, 0, -16 * (t - .40) / .12, 0)
        elif .52 < t < .80:
            o['lance'] = (0, 0, 0, 0, 0, -40)
        o['body'] = (K(0, -3, -4, 3, 1, 0, 0), 0, 0, 0, 0, 0)
        o['neck'] = (K(0, 5, 6, -12, 4, 0, 0), 0, 0, 0, 0, 0); o['tail'] = (K(0, -8, -12, -26, 0, 0, 0), 0, 8 * sin(a), 0, 0, 0)
        o['fr'] = (K(0, -14, -10, 4, 0, 0, 0), 0, 0, 0, 0, 0); o['fr2'] = (K(0, 30, 20, 0, 0, 0, 0), 0, 0, 0, 0, 0)
    return o


def sword(m, t, sk):
    """치켜든 칼: 말이 앞발을 들 때 뒤로 젖혔다가 크게 내려친다"""
    a = 2 * pi * t
    o = lancer(m, t, sk)
    if m == 0:
        o['arm_r'], o['lance'] = (4 * sin(a), 0, 3 * sin(a + 1), 0, 0, 0), (5 * sin(a + .5), 0, 0, 0, 0, 0)
    elif m == 1:
        o['arm_r'], o['lance'] = (10 * sin(a + 1) - o['rider'][0] * .6, 0, 0, 0, 0, 0), (12 + 6 * sin(a), 0, 0, 0, 0, 0)
    elif m == 2:
        K = track(0, .17, .30, .43, .55, .78, 1)(t)
        o['arm_r'] = (K(0, -34, -44, 62, 70, 20, 0), 0, K(0, -10, -14, 26, 30, 6, 0), 0, 0, 0)
        o['lance'] = (K(0, -30, -36, 48, 56, 14, 0), 0, 0, 0, 0, 0)
    return o


def bearing(az, el):
    """땅에서 본 방향의 틀: az 0 = 앞, -90 = 오른쪽, 90 = 왼쪽, el = 위로 든 각. 둘째 축은 왼쪽으로 쓸 때 날이 앞서는 쪽이다"""
    a, e = math.radians(az), math.radians(el)
    u, w = np.array([sin(a) * cos(e), -cos(a) * cos(e), sin(e)]), np.array([cos(a), sin(a), 0])
    return np.stack([u, w, np.cross(u, w)], 1)


def held(o, sk, world):
    """손의 무기를 땅에서 본 각(world)으로 세운다"""
    o['lance'] = (0,) * 6
    o['lance'] = (*euler(solve(o, sk)[1]['arm_r'][0].T @ world), 0, 0, 0)


def fallen(o, tilt):
    """손을 떠난 무기가 눕도록: tilt = 처음 자세에서 땅과 나란해질 때까지 앞으로 도는 각"""
    if 'lance@' in o:
        v = o['lance@']; o['lance@'] = (v[0] / 58 * tilt, *v[1:])


def steady(o, sk, K, a):
    """공격할 때 말은 네 발로 서 있다(사용자 2026-12-28): 몸무게만 뒤와 앞으로 조금 옮긴다. K의 때는 일곱"""
    phi, y = K(0, -1.2, -1.5, 1.8, 1.5, 0, 0), K(0, .07, .09, -.08, -.07, 0, 0)
    dy, dz = about(phi, 0, 1.9); lean = math.degrees(y / 1.75) - phi
    for k in ('fr', 'fl', 'rr', 'rl'):
        o[k], o[k + '2'] = (lean, 0, 0, 0, 0, 0), (0,) * 6
    o['body'] = (phi, 0, 0, 0, dy + y, dz)
    o['neck'] = (K(0, -3, -4, 9, 8, 2, 0), 0, K(0, 5, 6, -7, -6, 3, 0), 0, 0, 0); o['tail'] = (K(0, -4, -6, -14, -8, 0, 0), 0, 12 * sin(a), 0, 0, 0)
    o['flag'] = (0, 0, K(0, 8, -6, 14, -8, 4, 0), 0, 0, 0)


def bend(S, E, H, T, pole):
    """두 마디 팔: 어깨 S, 팔꿈치 E, 손 H(처음 자리)를 손이 T에 닿게 굽힌다. pole = 팔꿈치가 갈 쪽. 돌려주는 것: 위팔과 팔뚝의 회전, 손이 닿은 자리"""
    p, q = np.linalg.norm(E - S), np.linalg.norm(H - E)
    d = T - S; D = min(max(np.linalg.norm(d), abs(p - q) * 1.05), (p + q) * .995); d = d / np.linalg.norm(d); T = S + d * D
    v = pole - d * (pole @ d); v = v / np.linalg.norm(v); c = (p * p + D * D - q * q) / (2 * p * D)
    N = S + d * p * c + v * p * math.sqrt(max(1 - c * c, 0))
    def frame(u, n):
        u, n = u / np.linalg.norm(u), n / np.linalg.norm(n); return np.stack([u, n, np.cross(u, n)], 1)
    n0, n1 = np.cross(E - S, H - S), np.cross(N - S, T - S)
    return frame(N - S, n1) @ frame(E - S, n0).T, frame(T - N, n1) @ frame(H - E, n0).T, T


def attach(o, sk, n, R, at):
    """뼈 n을 땅에서 본 회전 R과 자리 at에 둔다(부모에서 본 값으로 적는다)"""
    o[n] = (0,) * 6; Rp, Tp = solve(o, sk)[1][sk[n][0]]
    o[n] = (*euler(Rp.T @ R), *(Rp.T @ (at - Rp @ sk[n][1] - Tp)))


GRIP = .56                                                      # 두 손 사이(m)


def glaive(m, t, sk):
    """월도(조선 장군): 말을 세워 두고 두 손으로 자루를 잡아, 몸을 틀어 오른쪽 뒤로 젖혔다가 앞을 가로로 크게 쓸고 되받아 돌려 온다"""
    a = 2 * pi * t
    o = lancer(m, t, sk); rest = bearing(-90, 80); H = sk['lance'][1]
    if m != 2:                      # 오른손만으로 들고, 월도는 그 손을 따라간다
        if m == 0: o['arm_r'] = (4 * sin(a), 0, 3 * sin(a + 1), 0, 0, 0)
        elif m == 1: o['arm_r'] = (10 * sin(a + 1) - o['rider'][0] * .6, 0, 0, 0, 0, 0)
        if 'lance@' not in o:
            o['lance'] = (0,) * 6; R, T = solve(o, sk)[1]['fore_r']
            attach(o, sk, 'lance', [bearing(-90, 80 + 4 * sin(a + .5)) @ rest.T, bearing(-112 + 5 * sin(a), 48 + 6 * sin(a + .6)) @ rest.T, None, R][m], R @ H + T)
        fallen(o, 90)
        return o
    K = track(0, .17, .27, .50, .58, .80, 1)(t); steady(o, sk, K, a)
    o['rider'] = (K(0, -5, -7, 10, 10, 1, 0), 0, K(0, -40, -50, 46, 54, -20, 0), 0, 0, 0); o['seat'] = (0, 0, 0, 0, 0, K(0, .06, .08, .05, .03, .04, 0))
    for k in ('arm_r', 'arm_l', 'fore_r', 'fore_l', 'lance'):
        o[k] = (0,) * 6
    Rr, Tr = solve(o, sk)[1]['rider']; mid = (sk['arm_r'][1] + sk['arm_l'][1]) / 2; h = H - mid
    # 오른손의 자리와 자루의 방향: 기수의 몸에서 본 값(몸을 틀면 함께 돈다)
    at = mid + np.array([K(h[0], -.76, -.76, .28, .36, -.52, h[0]), K(h[1], -.02, .04, -.84, -.78, -.60, h[1]), K(h[2], .22, .18, .02, -.02, .42, h[2])])
    G = bearing(K(-90, -122, -132, 66, 82, -64, -90), K(80, 38, 28, 16, 14, 52, 80))
    left = sk['fore_l'][1] + (sk['rein'] if 'rein' in sk else np.array([-.25, -.55, -.06])); w = K(0, 1, 1, 1, 1, 1, 0)
    A, B, at = bend(sk['arm_r'][1], sk['fore_r'][1], H, at, np.array([-.75, .25, -.6]))
    o['arm_r'], o['fore_r'] = (*euler(A), 0, 0, 0), (*euler(A.T @ B), 0, 0, 0)
    C, D, got = bend(sk['arm_l'][1], sk['fore_l'][1], left, left + (at - G[:, 0] * GRIP - left) * w, np.array([.45, .35, -.8]))
    if w > 0:
        n = turn(np.eye(3), C, 1); o['arm_l'], o['fore_l'] = (*euler(n), 0, 0, 0), (*euler(C.T @ D), 0, 0, 0)
    attach(o, sk, 'lance', Rr @ G @ rest.T, Rr @ at + Tr)
    glaive.gap = float(np.linalg.norm(got - (at - G[:, 0] * GRIP))) if w == 1 else 0.0
    return o


def point(m, t, sk):
    """앞으로 겨눈 칼(홍의장군): 달릴 때 겨눈 채 버티고, 공격할 때 팔을 머리 뒤까지 넘겼다가 앞아래로 크게 내려베고 올려벤다"""
    a = 2 * pi * t
    o = lancer(m, t, sk)
    if m == 0:
        o['arm_r'], o['lance'] = (4 * sin(a), 0, 4 * sin(a + 1), 0, 0, 0), (5 * sin(a + .5), 0, 0, 0, 0, 0)
    elif m == 1:
        o['arm_r'], o['lance'] = (5 * sin(a + 1) - o['rider'][0] * .8, 0, 0, 0, 0, 0), (4 * sin(a), 0, 0, 0, 0, 0)
    elif m == 2:
        K = track(0, .16, .25, .48, .55, .78, 1)(t)
        steady(o, sk, K, a)
        o['rider'] = (K(0, -9, -12, 25, 24, -2, 0), 0, K(0, -30, -36, 32, 36, -16, 0), 0, 0, 0); o['seat'] = (0, 0, 0, 0, 0, K(0, .10, .12, 0, 0, .05, 0))
        o['arm_r'] = (K(0, -118, -134, 40, 46, -58, 0), 0, K(0, -12, -14, -6, -4, -12, 0), 0, 0, 0)
        held(o, sk, rot(K(0, -146, -168, 62, 74, -64, 0), 0, K(0, -12, -12, 14, 18, -10, 0)))
    else:
        fallen(o, 31)
    return o


def foot(m, t, sk, kind):
    """걷는 군사. kind = 'shield' 칼과 방패, 'staff' 긴 자루, 'sword' 치켜든 칼, 'gun' 조총. 각의 뜻: 팔과 다리는 -가 앞, 무기는 땅에서 본 앞으로 기운 각(up)"""
    a = 2 * pi * t
    up = {'shield': 25, 'staff': 0, 'sword': 0, 'gun': 0}[kind]
    ar, fr, al, fl, sh = {'shield': (8, -70, -30, -62, 0), 'staff': (-12, -62, 6, -14, 0), 'sword': (0, 0, 8, -16, 0), 'gun': (34, 0, 34, 0, 0)}[kind]
    lean, twist, z, y, phi, head = 0, 0, 0, 0, 0, 0
    L = dict(leg_r=0, leg_l=0, shin_r=0, shin_l=0)
    if m == 0:
        s = sin(a)
        lean, twist, z, head = 2 * s, 4 * sin(a), .02 * s, 5 * sin(a + .8)
        ar += 4 * sin(a + .5); fr += 3 * s; al += 4 * sin(a + 1); fl -= 4 * sin(a + .6); up += 4 * sin(a + .4)
        if kind == 'gun':
            al = ar
    elif m == 1:                    # 달리기: 다리를 크게 엇갈리고 몸을 숙인다
        lean, z, twist = 17, .10 * abs(sin(a)) - .06, 9 * sin(a)
        for k, q in (('r', 0), ('l', pi)):
            L['leg_' + k] = -44 * sin(a + q) - 6; L['shin_' + k] = 12 + 62 * max(0, cos(a + q))
        if kind == 'shield':
            ar += 30 * sin(a); fr -= 20; al -= 12 + 6 * sin(a); up = 50 + 15 * sin(a)
        elif kind == 'staff':
            ar += 12 * sin(a); al += 34 * sin(a); fl -= 50; up = 42 + 6 * sin(a)
        elif kind == 'sword':
            ar += 8 * sin(a) - 8; al += 36 * sin(a); fl -= 50; up = 14 + 8 * sin(a)
        else:
            ar = al = 30 + 5 * sin(a)
    elif m == 2:
        K = track(0, .18, .30, .42, .55, .78, 1)(t)
        if kind == 'gun':           # 겨누고 쏜다: 반동으로 밀렸다가 총을 내린다
            K = track(0, .24, .42, .455, .56, .82, 1)(t)
            ar = al = K(34, 1, 0, -17, -6, 16, 34)
            lean, twist, y, head = K(0, 5, 7, -11, -3, 0, 0), K(0, -7, -8, 8, 2, 0, 0), K(0, 0, 0, .26, .16, 0, 0), K(0, 6, 7, -6, 0, 0, 0)
            L['leg_l'], L['shin_l'] = K(0, -24, -26, -20, -18, 0, 0), K(0, 18, 20, 10, 10, 0, 0); L['leg_r'] = K(0, 14, 15, 22, 16, 0, 0); z = K(0, -.10, -.11, -.10, -.07, 0, 0)
        else:                       # 뒤로 크게 젖혔다가 앞발을 내디디며 내려친다
            lean, twist = K(0, -12, -15, 30, 28, 8, 0), K(0, -26, -32, 34, 28, 6, 0)
            y, z = K(0, .15, .2, -1.05, -1.0, -.3, 0), K(0, 0, .02, -.24, -.24, -.04, 0)
            L['leg_l'], L['shin_l'] = K(0, -22, -34, -52, -50, -12, 0), K(0, 26, 40, 34, 32, 10, 0); L['leg_r'], L['shin_r'] = K(0, 8, 10, 36, 34, 6, 0), K(0, 0, 0, 12, 12, 8, 0)
            if kind == 'shield':
                ar, fr, up = K(ar, -130, -150, -62, -50, -20, ar), K(fr, -60, -66, -12, -10, -50, fr), K(up, -30, -44, 112, 122, 60, up)
                al, fl = K(al, -58, -62, -4, 0, -20, al), K(fl, -50, -52, -58, -60, -60, fl)
            elif kind == 'staff':
                ar, fr, up = K(ar, -120, -138, -70, -60, -30, ar), K(fr, -52, -58, -14, -14, -50, fr), K(up, -34, -46, 100, 106, 44, up)
                al, fl = K(al, -110, -126, -62, -54, -20, al), K(fl, -60, -66, -20, -20, -30, fl)
            else:
                ar, fr, up = K(0, -28, -36, 78, 86, 20, 0), 0, K(0, -34, -48, 104, 112, 34, 0)
                al, fl = K(al, -40, -46, 46, 40, 10, al), K(fl, -40, -44, -30, -24, -16, fl)
    if m == 3:                      # 맞고 튕겨 뒤로 나가떨어진다. 무기는 손을 떠난다
        u = min(max((t - .06) / .50, 0), 1); w = ease(.56, .76, t); H = float(sk['torso'][1][2])
        phi = -90 * ease(.04, .56, t)
        K = track(0, .16, .42, .60, .76, 1)(t)
        lift = 4 * .75 * u * (1 - u) + .30 * u + .07 * sin(pi * w)
        R = dict(body=(phi, 0, 24 * u, 0, -.2 + (.2 + 0.0) * 1 + .1 * u, lift), torso=(K(0, 22, 14, -4, 0, 0), 0, 0, 0, 0, 0), head=(K(0, 24, 12, -14, 0, 0), 0, K(0, 0, 14, 24, 26, 26), 0, 0, 0))
        R['leg_r'], R['leg_l'] = (K(0, -44, -60, -18, -4, -4), 0, K(0, 0, 0, -8, -10, -10), 0, 0, 0), (K(0, -22, -34, -26, -8, -8), 0, K(0, 0, 0, 10, 14, 14), 0, 0, 0)
        R['shin_r'], R['shin_l'] = (K(0, 30, 50, 30, 10, 10), 0, 0, 0, 0, 0), (K(0, 20, 60, 40, 22, 22), 0, 0, 0, 0, 0)
        b = 0 if kind in ('gun', 'sword') else -40
        R['arm_r'], R['arm_l'] = (K(ar, b - 60, b - 90, b - 100, b - 90, b - 90), 0, K(0, -10, -30, -40, -46, -46), 0, 0, 0), (K(al, -60, -110, -120, -110, -110), 0, K(0, 10, 30, 44, 50, 50), 0, 0, 0)
        if kind == 'sword':             # 처음부터 치켜든 팔이라 덜 돌린다
            R['arm_r'] = (K(ar, -24, -34, -22, -8, -8), 0, K(0, -6, -14, -18, -20, -20), 0, 0, 0)
        R['fore_r'], R['fore_l'] = (K(fr, fr * .5, -20, -10, -8, -8) if kind not in ('gun', 'sword') else 0, 0, 0, 0, 0, 0), (K(fl, -40, -20, -16, -10, -10) if kind != 'gun' else 0, 0, 0, 0, 0, 0)
        if t > .12:
            q = min((t - .12) / .52, 1); g0 = np.array([-.8, -.5, H + .7]); g1 = np.array([-1.35, -.7, .10])
            R['weapon@'] = ((0 if kind == 'gun' else 90) * ease(0, .85, q), (90 * q if kind == 'gun' else 0), -58 * q, *(g0 + (g1 - g0) * q + np.array([0, 0, 4 * .8 * q * (1 - q)])))
            if kind == 'shield':
                g1 = np.array([1.3, -.9, .16]); g0 = np.array([.75, -.7, H + .3])
                R['shield@'] = (-88 * ease(0, .85, q), 0, 160 * q, *(g0 + (g1 - g0) * q + np.array([0, 0, 4 * .6 * q * (1 - q)])))
        return R
    o = dict(body=(phi, 0, 0, 0, y, z), torso=(lean, 0, twist, 0, 0, 0), head=(head - lean * .6, 0, -twist * .7, 0, 0, 0), arm_r=(ar, 0, 0, 0, 0, 0), arm_l=(al, 0, 0, 0, 0, 0), fore_r=(fr, 0, 0, 0, 0, 0), fore_l=(fl, 0, 0, 0, 0, 0))
    o['weapon'] = (0,) * 6 if kind == 'gun' else (up - lean - ar - fr, 0, 0, 0, 0, 0)
    o['shield'] = (-lean - al - fl, 0, -twist * .8, 0, 0, 0)
    for k, v in L.items():
        o[k] = (v, 0, 0, 0, 0, 0)
    return o


def man(kind):
    return lambda m, t, sk: foot(m, t, sk, kind)


def crew(R, m, t, sk):
    """병기를 부리는 군사들: 숨쉬기, 밀고 걷기, 뒤로 나가떨어지기"""
    for i in range(1, 4):
        n = f'm{i}'
        if n not in sk:
            continue
        a = 2 * pi * t + i * 1.9; h = np.array(sk[n][1], float)
        if m == 0:
            R[n + 'u'] = (2.5 * sin(a), 0, 4 * sin(a + .7), 0, 0, 0)
        elif m == 1:
            R[n + 'u'] = (13, 0, 4 * sin(a), 0, 0, .05 * abs(sin(a))); R[n + 'r'], R[n + 'l'] = (34 * sin(a), 0, 0, 0, 0, 0), (-34 * sin(a), 0, 0, 0, 0, 0)
        elif m == 3:
            u = min(max((t - .05 - i * .03) / .42, 0), 1); sx = 1 if h[0] >= 0 else -1
            R[n + '@'] = (-88 * ease(0, .9, u), 0, sx * 35 * u, h[0] + sx * .5 * u, h[1] + 1.1 * u, h[2] * (1 - u) + 4 * .7 * u * (1 - u) + .28 * u)
            R[n + 'r'], R[n + 'l'] = (-34 * sin(pi * u), 0, 0, 0, 0, 0), (-18 * sin(pi * u) - 8 * u, 0, 0, 0, 0, 0)
    return R


def engine(m, t, sk, kind):
    """수레 병기. kind = 'ram' 들이받기, 'rocket' 신기전, 'mortar' 완구, 'bow' 큰 쇠뇌"""
    a = 2 * pi * t; w = np.array(sk['wheel_f'][1], float); r = w[2]
    R = {'body': (0,) * 6}
    ax = {'ram': (0, -1, 0), 'rocket': (0, -.88, .475), 'mortar': (0, -.845, .534), 'bow': (0, -.99, .13)}[kind]; ax = np.array(ax)
    if m == 0:
        R['gun'] = (.5 * sin(a), 0, 0, 0, 0, 0)
    elif m == 1:
        R['body'] = (.8 * sin(2 * a), .8 * sin(a), 0, 0, 0, .03 * abs(sin(2 * a))); R['wheel_f'] = R['wheel_r'] = (120 * t, 0, 0, 0, 0, 0)
    elif m == 2 and kind == 'ram':        # 뒤로 물렀다가 내달아 들이받는다
        K = track(0, .22, .30, .46, .52, .60, 1)(t)
        y = K(0, .55, .6, -1.7, -1.75, -1.55, 0); R['body'] = (K(0, -2, -3, 3, 8, -2, 0), 0, 0, 0, y, 0); R['wheel_f'] = (-y / r * 57.3, 0, 0, 0, 0, 0)
        crew(R, 1, (t * 3) % 1, sk); return R
    elif m == 2:                          # 겨눔, 발사, 반동
        K = track(0, .25, .40, .44, .60, .80, 1)(t); kick = {'rocket': .22, 'mortar': .6, 'bow': .16}[kind]
        y = K(0, 0, 0, kick, kick * .8, kick * .3, 0); R['body'] = (K(0, 0, 0, -kick * 11, 2, 0, 0), 0, 0, 0, y, 0); R['wheel_f'] = R['wheel_r'] = (-y / r * 57.3, 0, 0, 0, 0, 0)
        R['gun'] = (K(0, -5, -5, -11, -4, 0, 0), 0, 0, 0, 0, 0)
        if t >= .40:
            q = (t - .40) / .16
            if q < 1:
                d = ax * 13 * q; d[2] -= 2.2 * q * q
                R['rocket'] = (22 * q, 0, 0, *d)
            else:                         # 날아간 뒤: 안에 숨겼다가 다시 재운다
                k = 1 - ease(.84, 1, t); R['rocket'] = (0, 0, 0, *(-ax * .55 * k if kind != 'bow' else np.array([0, .9 * k, -1.0 * k])))
        crew(R, 0, t, sk)
        for i in (1, 2, 3):
            if f'm{i}u' in sk:
                R[f'm{i}u'] = (K(0, 14, 18, -16, -8, 0, 0), 0, K(0, 10, 12, -10, 0, 0, 0), 0, 0, 0)
        return R
    elif m == 3:                          # 바퀴가 빠져 굴러가고 수레가 주저앉는다
        u = ease(.04, .34, t); b = sin(pi * min(max((t - .34) / .16, 0), 1)); q = ease(.05, .85, t)
        R['body'] = (9 * u - 3 * b, -7 * u + 2 * b, 5 * u, 0, 0, -(r * .62) * u + .10 * b); g = {'ram': 52, 'bow': 2}.get(kind, 22); R['gun'] = (g * u - 6 * b, (16 if kind == 'bow' else 6) * u, 0, 0, -.15 * u, (-.62 if kind == 'bow' else -.12) * u)
        R['wheel_f@'] = (100 * q, 0, -14 * q, w[0] - .1 * q, w[1] - 1.5 * q, w[2])
        if 'mag' in sk:                   # 화살 상자가 떨어져 나간다
            k = min(max((t - .10) / .45, 0), 1); g0 = sk['mag'][1]
            if k > 0: R['mag@'] = (0, 84 * ease(0, .9, k), -20 * k, g0[0] + 2.3 * k, g0[1] - .3 * k, g0[2] * (1 - k) + .45 * k + 2.4 * k * (1 - k))
        if sk['wheel_r'][1][1] != w[1]:
            v = np.array(sk['wheel_r'][1], float); R['wheel_r@'] = (-90 * q, 0, 16 * q, v[0], v[1] + 1.1 * q, v[2])
    return crew(R, m, t, sk)


def elephant(m, t, sk):
    a = 2 * pi * t; g = lambda x: (x, 0, 0, 0, 0, 0); R = {}
    if m == 0:
        R.update(body=(0, 0, 0, 0, 0, .02 * sin(a)), neck=(2.5 * sin(a), 0, 3 * sin(a + 1), 0, 0, 0), trunk=(-8 + 8 * sin(a), 0, 7 * sin(a + .6), 0, 0, 0), trunk2=(-14 + 12 * sin(a - .7), 0, 0, 0, 0, 0), tail=(6, 13 * sin(a), 0, 0, 0, 0), howdah=(0, .8 * sin(a), 0, 0, 0, 0), rider=(2 * sin(a), 0, 5 * sin(a + 1), 0, 0, 0))
    elif m == 1:
        R.update(body=(1.2 * sin(2 * a), 2 * sin(a), 0, 0, 0, .06 * abs(sin(a))), neck=(5 * sin(2 * a), 0, 3 * sin(a), 0, 0, 0), trunk=(-22 + 10 * sin(a), 0, 0, 0, 0, 0), trunk2=g(-26 + 12 * sin(a - .8)), tail=(16, 16 * sin(a), 0, 0, 0, 0), howdah=(1.5 * sin(2 * a), -2.5 * sin(a), 0, 0, 0, 0), rider=g(5 + 4 * sin(2 * a)))
        for k, q in (('fr', 0), ('rl', .35), ('fl', pi), ('rr', pi + .35)):
            R[k] = g(-26 * sin(a + q)); R[k + '2'] = g((30 if k[0] == 'f' else 24) * max(0, cos(a + q)))
    elif m == 2:                          # 앞발을 들고 일어섰다가 내달아 상아로 쳐올린다
        K = track(0, .20, .30, .44, .54, .72, 1)(t); p = K(0, -13, -15, 5, 0, 0, 0)
        R.update(body=(p, 0, 0, 0, K(0, .25, .3, -1.3, -1.35, -.6, 0), max(-p, 0) * .032), neck=g(K(0, -14, -16, 22, -26, -8, 0)), trunk=g(K(0, -58, -70, -12, -76, -30, 0)), trunk2=g(K(0, -50, -62, -10, -58, -20, 0)), tail=g(K(0, 30, 34, -8, 30, 10, 0)), howdah=g(K(0, 5, 6, -4, 3, 0, 0)), rider=g(K(0, 12, 16, -14, 6, 0, 0)))
        for k, d in (('fr', 0), ('fl', 9)):
            R[k] = g(K(0, -34 - d, -44 + d, -16 + d * 2, 6 + d, 0, 0)); R[k + '2'] = g(K(0, 56, 62, 4, 0, 0, 0))
        for k in ('rr', 'rl'):
            R[k] = g(K(0, 13, 15, 16, 8, 2, 0))
    else:                                 # 앞무릎을 꿇고 옆으로 쓰러진다. 망루와 몰이꾼은 튕겨 나간다
        K = track(0, .10, .34, .44, .70, .78, .86, 1)(t); q = min(max((t - .38) / .40, 0), 1)
        R.update(body=(K(0, -5, 13, 12, 0, 0, 0, 0), K(0, 0, 0, 6, 86, 82, 85, 85), 0, 0, 0, K(0, .12, -.35, -.3, 1.02, 1.08, 1.0, 1.0)), neck=g(K(0, -18, 14, 8, -6, 4, 0, 0)), trunk=g(K(0, -60, -20, -30, -24, -14, -18, -18)), trunk2=g(K(0, -50, -10, -20, -30, -20, -24, -24)), tail=g(K(0, 30, 0, 10, 10, 0, 0, 0)))
        for k in ('fr', 'fl'):
            R[k] = g(K(0, -10, -52, -50, -24, -16, -18, -18)); R[k + '2'] = g(K(0, 10, 96, 92, 40, 26, 30, 30))
        for k in ('rr', 'rl'):
            R[k] = g(K(0, 6, -10, -8, 14, 8, 10, 10)); R[k + '2'] = g(K(0, 0, 8, 10, 16, 12, 14, 14))
        if q > 0:
            h = np.array(sk['howdah'][1], float); d = np.array(sk['rider'][1], float); f = 4 * q * (1 - q)
            R['howdah@'] = (0, 80 * ease(0, .9, q), 14 * q, h[0] + 1.9 * q, h[1] + .3 * q, h[2] * (1 - q) + .95 * q + .25 * f); R['rider@'] = (-80 * ease(0, .9, q), 0, 50 * q, d[0] + .6 * q, d[1] - 2.0 * q, d[2] * (1 - q) + .3 * q + .9 * f)
    return R


def eng(kind):
    return lambda m, t, sk: engine(m, t, sk, kind)


def elbow(A, B, L):
    """길이 L의 사슬을 두 마디로 볼 때 아래로 처진 마디의 자리"""
    M = (A + B) / 2; d = B - A; D = np.linalg.norm(d); d = d / max(D, 1e-6)
    v = np.array([0, 0, -1.]) - d * -d[2]; v = v / max(np.linalg.norm(v), 1e-6)
    return M + v * math.sqrt(max((L / 2) ** 2 - (D / 2) ** 2, 0))


def aim(a, b):
    """방향 a를 b로 돌리는 가장 짧은 회전"""
    a, b = a / np.linalg.norm(a), b / np.linalg.norm(b); v = np.cross(a, b); c = a @ b
    K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]]); return np.eye(3) + K + K @ K / max(1 + c, 1e-6)


def beast(m, t, sk, kind):
    """네발짐승(뼈 이름 앞에 t). kind = 'tiger' 덮치기, 'ox' 뿔로 받기"""
    a = 2 * pi * t; g = lambda x: (x, 0, 0, 0, 0, 0); R = {}; tiger = kind == 'tiger'; h = float(sk['tneck'][1][2])
    if m == 0:
        R.update(tbody=(0, 0, 0, 0, 0, .015 * sin(a)), tneck=(3 * sin(a), 0, (9 if tiger else 5) * sin(a + .8), 0, 0, 0), ttail=(6 + 4 * sin(a), 0, 22 * sin(a), 0, 0, 0), ttail2=(0, 0, 30 * sin(a - .9), 0, 0, 0))
    elif m == 1:
        A = 6 if tiger else 3; phi = A * sin(a); dy, dz = about(phi, 0, h * .8)
        R.update(tbody=(phi, 0, 0, 0, dy, dz + (.10 + .13 * sin(a + 1.9)) * (1 if tiger else .6)), tneck=g(-phi * .5 + 7 * sin(a + 2.6)), ttail=(-46 + 12 * sin(a), 0, 8 * sin(a), 0, 0, 0), ttail2=g(-14 + 16 * sin(a - .8)))
        for k, ph, f in (('fr', 0, 1), ('fl', .10, 1), ('rr', .50, 0), ('rl', .60, 0)):
            q = 2 * pi * (t + ph); s = 1 if tiger else .62
            R['t' + k] = g((-42 if f else 38) * s * (sin(q) if f else -sin(q))); R['t' + k + '2'] = g((66 if f else -44) * s * max(0, cos(q)) ** 1.3)
    elif m == 2 and tiger:                # 웅크렸다가 뛰어올라 앞발로 덮친다
        K = track(0, .18, .28, .42, .54, .76, 1)(t); p = K(0, 5, 7, -26, 6, 0, 0); hop = K(0, -.16, -.20, .95, .02, 0, 0); dy, dz = about(p, 0, h * .7)
        R.update(tbody=(p, 0, 0, 0, dy + K(0, .30, .38, -1.35, -1.7, -.6, 0), dz + hop), tneck=g(K(0, -10, -14, -12, 24, 4, 0)), ttail=(K(0, -30, -44, -62, -20, -8, 0), 0, 10 * sin(2 * a), 0, 0, 0), ttail2=g(K(0, -20, -30, -20, 10, 0, 0)))
        for k, d in (('fr', 0), ('fl', 14)):
            R['t' + k] = g(K(0, 14, 18, -66 + d, -20 + d, 4, 0)); R['t' + k + '2'] = g(K(0, -10, -14, 30 + d, 6, 0, 0))
        for k, d in (('rr', 0), ('rl', 10)):
            R['t' + k] = g(K(0, -14, -18, 46 - d, -10 + d, 0, 0)); R['t' + k + '2'] = g(K(0, 20, 26, -14, 4, 0, 0))
    elif m == 2:                          # 고개를 숙이고 내달아 뿔로 쳐올린다
        K = track(0, .20, .30, .44, .54, .72, 1)(t); p = K(0, -5, -6, 6, -5, 0, 0)
        R.update(tbody=(p, 0, 0, 0, K(0, .35, .42, -1.5, -1.55, -.6, 0), abs(p) * .02), tneck=g(K(0, 14, 24, 34, -30, -8, 0)), ttail=g(K(0, -20, -30, -46, -20, 0, 0)), ttail2=g(K(0, -10, -20, -20, 10, 0, 0)), load=g(K(0, 3, 4, -5, 4, 0, 0)))
        for k, d in (('fr', 0), ('fl', 8)):
            R['t' + k] = g(K(0, -26 + d, -30 + d, 14 + d, 8, 0, 0)); R['t' + k + '2'] = g(K(0, 34, 40, 4, 0, 0, 0))
        for k in ('rr', 'rl'):
            R['t' + k] = g(K(0, 8, 10, 24, 14, 2, 0)); R['t' + k + '2'] = g(K(0, 0, 0, -10, -4, 0, 0))
    else:                                 # 놀라 머리를 쳐들었다가 옆으로 쓰러진다
        K = track(0, .12, .32, .62, .72, 1)(t); o = sk['tbody'][1]; s = 1 if tiger else -1; lie = 82 * s       # 곁의 사람에게서 먼 쪽으로
        R['tbody@'] = (K(0, -12, 8, 2, 0, 0), K(0, 0, 8 * s, lie, lie - 4 * s, lie), K(0, 0, 4 * s, 12 * s, 14 * s, 14 * s), o[0] + s * .5 * ease(.2, .6, t), o[1] + .25 * ease(0, .3, t), o[2] + K(0, .25, -.05, h * .34, h * .36, h * .34))
        R['tneck'] = (K(0, -26, 20, -4, 6, 4), 0 if tiger else K(0, 0, 10, 44, 40, 42), K(0, 0, 0, 14 * s, 10 * s, 10 * s), 0, 0, 0); R['ttail'], R['ttail2'] = g(K(0, -50, -10, 10, 4, 6)), g(K(0, -20, 10, 20, 10, 12))
        for k, d in (('fr', 0), ('fl', 14)):
            R['t' + k] = g(K(0, -34 + d, -44, -18 - d, -22 - d, -20 - d)); R['t' + k + '2'] = g(K(0, 50, 80, 34, 26, 30))
        for k, d in (('rr', 0), ('rl', 12)):
            R['t' + k] = g(K(0, 10, -20, 14 - d, 10 - d, 12 - d)); R['t' + k + '2'] = g(K(0, 0, 24, 14, 10, 12))
    return R


def keeper(kind):
    """조련사(foot의 동작)와 호랑이, 둘 사이의 사슬"""
    def f(m, t, sk):
        o = foot(m, t, sk, kind); v = o.pop('body'); O = sk['hbody'][1]
        for k in [k for k in o if k.endswith('@')]:
            q = o[k]; o[k] = (*q[:3], q[3] + O[0], q[4] + O[1], q[5])
        if m == 3: o['hbody@'] = (*v[:3], O[0] + v[3], O[1] + v[4], O[2] + v[5])
        else: o['hbody'] = v
        o.update(beast(m, t, sk, 'tiger')); H, C, E = (sk[n][1] for n in ('ch1', 'ch2', 'ch3')); L = 2 * np.linalg.norm(E - H)
        if m < 3:
            W = solve(o, sk)[1]; h, c = W['shield'][0] @ sk['shield'][1] + W['shield'][1], W['ring'][0] @ C + W['ring'][1]; e = elbow(h, c, L); e[2] = max(e[2], .05)
        else:                             # 놓친 사슬은 땅에 떨어진다
            q = ease(.06, .5, t); h, c, e = (np.array([v[0], v[1], v[2] + (.10 - v[2]) * q]) for v in (H, C, E))
        for n, A, B, r in (('ch1', h, e, E - H), ('ch2', c, e, E - C)):
            o[n + '@'] = (*euler(aim(r, B - A)), *A)
        return o
    return f


def ox(m, t, sk):
    o = beast(m, t, sk, 'ox'); crew(o, m, t, sk)
    if m == 1:
        o['m1u'] = (8, 0, 4 * sin(2 * pi * t), 0, 0, 0)
    elif m == 2:                          # 군사는 소를 몰아 함께 내닫는다
        K = track(0, .20, .30, .44, .54, .72, 1)(t); o['m1'] = (0, 0, 0, 0, K(0, .30, .36, -1.2, -1.25, -.5, 0), 0); o['m1u'] = (K(0, -8, -10, 24, 14, 4, 0), 0, K(0, 0, 0, 10, 4, 0, 0), 0, 0, 0)
        o['m1r'], o['m1l'] = (K(0, 0, 0, 16, 10, 4, 0), 0, 0, 0, 0, 0), (K(0, 0, 0, -26, -16, -4, 0), 0, 0, 0, 0, 0)
    elif m == 3:                          # 짐은 튕겨 나가 떨어진다
        q = min(max((t - .16) / .5, 0), 1)
        if q > 0: L = sk['load'][1]; o['load@'] = (10 * q, -70 * ease(0, .9, q), -30 * q, L[0] - 3.1 * q, L[1] + .7 * q, L[2] * (1 - q) + .75 * q + 3 * .6 * q * (1 - q))
    return o


def sling(m, t, sk):
    """벽력거: 지렛대를 젖혔다가 군사들이 줄을 당기면 주머니가 돌아 돌을 던진다"""
    a = 2 * pi * t; R = engine(m if m != 2 else 0, t if m != 2 else 0, sk, 'ram')
    if m < 2:
        s = 2.5 * sin(a) if m == 0 else 3 * sin(2 * a); R['gun'] = (s, 0, 0, 0, 0, 0); R['sling'] = (-s * 2 + (0 if m == 0 else 6 * sin(2 * a - 1)), 0, 0, 0, 0, 0); R['pull'] = (-s, 0, 0, 0, 0, 0)
    elif m == 2:
        K = track(0, .24, .34, .45, .56, .78, 1)(t); T = .42; g = K(0, -24, -26, 32, 24, 4, 0)
        def pose(g, s): return {'gun': (g, 0, 0, 0, 0, 0), 'sling': (s, 0, 0, 0, 0, 0), 'pull': (-g, 0, 0, 0, 0, 0)}
        s = K(0, 24, 30, 150, 60, -20, 0); R.update(pose(g, s)); R['body'] = (K(0, -1, -1, 3, -2, 0, 0), 0, 0, 0, K(0, 0, 0, -.12, .12, .05, 0), 0)
        for i in (1, 2, 3): R[f'm{i}u'] = (K(0, 8, 10, -22, -14, -4, 0), 0, 0, 0, 0, 0)
        if T < t < .86:                   # 돌: 주머니를 떠나 앞으로 날아가고, 땅속으로 숨었다가 돌 상자에서 다시 온다
            q = (t - T) / .20; K0 = track(0, .24, .34, .45, .56, .78, 1)(T); W = solve(pose(K0(0, -24, -26, 32, 24, 4, 0), K0(0, 24, 30, 150, 60, -20, 0)), sk)[1]['rocket']; p = W[0] @ sk['rocket'][1] + W[1]
            if q < 1: R['rocket@'] = (300 * q, 0, 0, p[0], p[1] - 15 * q, p[2] + 5.5 * q - (p[2] + 5.5 + .8) * q * q)
            else:
                b = np.array([0, sk['wheel_r'][1][1], sk['wheel_r'][1][2] + .55]); R['rocket@'] = (0, 0, 0, *b)
        elif t >= .86:
            W = solve(R, sk)[1]['rocket']; p = W[0] @ sk['rocket'][1] + W[1]; b = np.array([0, sk['wheel_r'][1][1], sk['wheel_r'][1][2] + .55]); w = ease(.86, .98, t); R['rocket@'] = (0, 0, 0, *(b + (p - b) * w))
    else:
        u = ease(.04, .34, t); k = min(max((t - .16) / .44, 0), 1) ** 1.8; b = sin(pi * min(max((t - .60) / .14, 0), 1))      # 기둥 틀이 옆으로 넘어간다
        R['frame'] = (0, 74 * k - 4 * b, 0, .3 * k, 0, .25 * k); R['gun'] = (-16 * u + 3 * b, 0, 0, 0, 0, 0); R['sling'] = (16 * u, -60 * k, 0, 0, 0, 0); R['pull'] = (16 * u, -60 * k, 0, 0, 0, 0)
    return R


UNITS = {'jeolgang': man('staff'), 'geomcha': eng('ram'), 'hwacha': eng('rocket'), 'wangu': eng('mortar'), 'silla': eng('bow'), 'nan': elephant, 'paengbae': man('shield'), 'seungbyeong': man('staff'), 'uibyeong': man('sword'), 'jochong': man('gun'), 'gogu': lancer, 'hopyo': lancer, 'horo': lancer, 'mongol': archer, 'baekma': archer, 'baek': sword,
         # 삼국시대 지역 병종(2026-12-27)
         'daegeuk': man('staff'), 'hamjin': man('shield'), 'gangjok': lancer, 'wonyung': eng('bow'), 'baegi': man('staff'), 'mudang': man('shield'), 'haebeon': man('shield'), 'deunggap': man('shield'), 'maengsu': keeper('shield'), 'hwanggeon': man('staff'), 'byeokryeok': sling, 'mogu': ox, 'ohwan': keeper('shield'),
         # 조선 기마(2026-12-28)
         'janggun': glaive, 'gungsu': archer, 'hongui': point}


def turn(A, B, w):
    """두 방향 사이(0 = A, 1 = B)"""
    D = B @ A.T; ang = math.acos(max(-1, min(1, (np.trace(D) - 1) / 2)))
    if ang < 1e-5:
        return B
    if pi - ang < 1e-3:
        q = np.linalg.eigh((D + D.T) / 2)[1][:, -1]
    else:
        q = np.array([D[2, 1] - D[1, 2], D[0, 2] - D[2, 0], D[1, 0] - D[0, 1]]) / (2 * sin(ang))
    K = np.array([[0, -q[2], q[1]], [q[2], 0, -q[0]], [-q[1], q[0], 0]]); g = ang * w
    return (np.eye(3) + sin(g) * K + (1 - cos(g)) * K @ K) @ A


class Player:
    """동작에 두 가지를 바로잡아 돌려준다. ① 몸을 떠나는 것은 떠난 자리에서 이어진다. ② 떨어진 것은 땅 위에 놓인다"""
    def __init__(s, unit, path):
        d = np.load(path); n = [str(x) for x in d['names']]
        s.fn, s.first = UNITS[unit], {}
        s.sk = {k: (n[q] if q >= 0 else None, np.array(v, float)) for k, q, v in zip(n, d['parent'], d['pivot'])}
        s.pts = {k: d['pos'][d['bone'] == i].astype(float) for i, k in enumerate(n)}

    def root(s, n, loose):
        while n is not None and n not in loose:
            n = s.sk[n][0]
        return n

    def __call__(s, m, t):
        sk = s.sk; p = dict(s.fn(m, t, sk)); loose = [k[:-1] for k in p if k.endswith('@')]
        if m == 3:
            for n in loose:
                if n not in s.first:                          # 떠나기 바로 앞 장의 자리
                    k = 0
                    while k < 200 and n + '@' not in s.fn(3, k / 200, sk):
                        k += 1
                    t0 = max(k - 1, 0) / 200; q = {a: b for a, b in s.fn(3, t0, sk).items() if a != n + '@'}; R, T = solve(q, sk)[1][n]; s.first[n] = t0, R, R @ sk[n][1] + T
                t0, R0, at0 = s.first[n]; v = p[n + '@']; w = ease(t0, t0 + .22, t); R = turn(R0, rot(*v[:3]), w)
                p[n + '@'] = (*euler(R), *(at0 + (np.array(v[3:], float) - at0) * w))
        for _ in range(2 if m == 3 else 0):
            W = solve(p, sk)[1]; low = {}
            for n, P in s.pts.items():
                if len(P):
                    r = s.root(n, loose) or 'body'; low[r] = min(low.get(r, 9), (P @ W[n][0].T + W[n][1])[:, 2].min())
            for r, z in low.items():
                if r in loose and z < -.10:
                    v = p[r + '@']; p[r + '@'] = (*v[:5], v[5] - z - .10)
                elif r == 'body' and 'leg_r' in sk and z < -.10:
                    v = p['body']; p['body'] = (*v[:5], v[5] + min(-z - .10, .45))
        return solve(p, sk)
