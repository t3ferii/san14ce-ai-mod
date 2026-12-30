"""판옥선·거북선. 배의 길이와 본판은 각선도본 통영상선의 비율(상장 105자x39.7자, 본판 90자x18.4자)에서 시작했다.
지도에서 한눈에 갈리도록 판옥선은 위로 한 층 올리고(갑판 DECK, 지붕 꼭대기 RIDGE는 안택선과 같다), 거북선은 옆으로 펼쳤다(누선과 같은 폭).
사용자 2026-12-26 「판옥선을 좀 더 높이 … 거북선을 좀 더 옆으로 펼쳐서」, 「안택선도 판옥선하고 키맞추기」(ships1226-17·18)."""
from ship_lib import *

DECK, RIDGE = 2.0, 4.55     # 판옥선과 안택선의 갑판과 지붕 꼭대기 높이(m, 키우기 전)
# 만든 뒤 키우는 배율(폭, 길이, 높이). 2026-12-27 사용자 「지금 너무 쪼그매」. 지도 한 칸의 폭이 8.1 m라 길이는 10 m 안쪽으로 두고 폭과 높이를 키운다
TALL = 1.17                  # 판옥선과 안택선이 함께 쓰는 높이 배율(키맞추기)
GUN = dict(L=.66, r=.115, mat='gold', rim=1.3)   # 청동 총통. 지도에서 보이게 굵게(사용자 2026-12-27 「옆에 대포 도 추가할까?」)
PANOK, TURTLE = (1.42, 1.22, TALL), (1.32, 1.10, 1.40)

def korean_hull(s, w=1.0):
    yb = lambda t: lerp(-2.95, 3.0, t); yt = lambda t: lerp(-3.75, 3.72, t)
    lo = lambda t: (w * curve([(0, .50), (.25, .64), (.6, .67), (.85, .58), (1, .44)], t), yb(t), curve([(0, .02), (.12, -.2), (.25, -.3), (.75, -.3), (.88, -.18), (1, .05)], t))
    mi = lambda t: (w * curve([(0, .55), (.25, .86), (.6, .92), (.85, .78), (1, .56)], t), lerp(yb(t), yt(t), .5), lerp(lo(t)[2], hi(t)[2], .5))
    hi = lambda t: (w * curve([(0, .60), (.25, 1.0), (.6, 1.07), (.85, .92), (1, .66)], t), yt(t), curve([(0, .84), (.2, .60), (.45, .52), (.75, .58), (1, .92)], t))
    s.hull([lo, mi, hi], 8, 'wood_hull', 'wood_trim', deck='wood_deck')
    # 이물비우 가로 멍에와 키
    s.box((-.70, -3.84, .80), (.70, -3.70, .93), 'wood_trim'); s.box((-.76, 3.66, .88), (.76, 3.80, 1.0), 'wood_trim')
    s.both([(0, 3.05, -.28), (0, 3.62, -.28), (0, 3.95, .75), (0, 3.45, .75)], 'wood_trim'); s.beam((0, 3.62, .6), (0, 3.80, 1.35), .035, 'wood_trim')

def yokes(s, half, z, n=7, x=1.56):
    for i in range(n):
        y = lerp(-2.0, 1.95, i / (n - 1)); s.box((-x, y - .045, z - .07), (x, y + .045, z + .02), 'wood_trim')

def panokseon():
    s = Ship('판옥선'); korean_hull(s)
    H = [(1.0, -3.22), (1.40, -2.25), (1.43, 1.95), (1.12, 3.3)]; z0, za, zb, z1 = .60, 1.10, 1.52, DECK; z2 = z1 + .36
    yokes(s, H, z0); s.floor(H, z0, 'wood_trim', up=-1)
    # 노 젓는 층, 포 층, 갑판 아래 띠
    s.wall(H, z0, za, 'panel_k_plain', seg=.6, cap='paint_red'); s.wall(H, za, zb, 'panel_k', seg=.60, cap='paint_red'); s.wall(H, zb, z1, 'paint_green', seg=.6, cap='paint_red')
    s.floor(H, z1, 'wood_deck'); s.wall(H, z1, z2, 'panel_k', seg=.585, inside='wood_deck', cap='paint_red')
    for row, z in enumerate(((za + zb) / 2, z1 + .185)):
        for i in range(row, 7, 2):
            y = lerp(-2.25, 1.95, (i + .5) / 7)
            for sd in (1, -1): s.cannon((sd * 1.34, y, z), (sd, 0, .06), **GUN)
        for x in (-.33, .33): s.cannon((x, -3.12, z), (0, -1, .06), **GUN)
    # 장대(지휘대): 돌아가는 난간 위의 두 층 누각
    Y = .15; s.box((-.84, Y - .84, z1), (.84, Y + .84, z1 + .24), 'paint_green', skip='-z', top='wood_deck'); z = z1 + .24
    s.wall([(.64, Y - .64), (.64, Y + .64)], z, z + .62, 'panel_k_plain', seg=.64); s.box((-.70, Y - .70, z + .56), (.70, Y + .70, z + .66), 'paint_green', skip='+z -z')
    s.roof((0, Y, z + .64), 1.12, 1.12, .34, .52, lift=.12); z += .90
    s.box((-.60, Y - .60, z - .10), (.60, Y + .60, z), 'paint_green', skip='-z', top='wood_deck'); s.wall([(.58, Y - .58), (.58, Y + .58)], z, z + .2, 'panel_k_plain', seg=.58, inside='wood_deck', cap='paint_red')
    top = RIDGE - .46
    for x in (-.52, .52):
        for y in (-.52, .52): s.beam((x, Y + y, z), (x, Y + y, top), .045, 'paint_red')
    s.box((-.58, Y - .58, top - .10), (.58, Y + .58, top), 'paint_green', skip='+z -z'); s.roof((0, Y, top - .02), .94, .94, .48, .32, lift=.14, gable=1)
    s.box((-.16, Y - .1, z), (.16, Y + .22, z + .22), 'wood_trim', skip='-z')
    # 갑판 소품: 닻줄 물레, 승강구, 북
    for x in (-.42, .42): s.beam((x, -2.72, z1), (x, -2.72, z1 + .30), .04, 'wood_trim')
    s.tube([(-.50, -2.72, z1 + .24), (.50, -2.72, z1 + .24)], [.075, .075], 'wood_hull', n=6, cap0=True)
    for y in (-1.05, 1.22): s.box((.30, y - .2, z1), (.78, y + .2, z1 + .07), 'wood_trim', skip='-z', top='dark')
    s.tube([(-.62, 1.12, z1 + .24), (-.62, 1.42, z1 + .24)], [.19, .19], 'paint_red', n=8, cap0=True); s.box((-.72, 1.17, z1), (-.52, 1.37, z1 + .1), 'wood_trim', skip='-z')
    # 돛대 둘
    for y, h, w, sh, sz in ((-1.85, 4.75, 1.45, 1.80, 2.72), (2.05, 5.55, 1.80, 2.30, 2.95)):
        s.tube([(0, y, z1), (0, y + .08, h)], [.06, .035], 'wood_trim', n=6); s.sail((0, y - .06, sz), w, sh, 'sail_k', yaw=.38, top=.9, rake=.12, offset=.06)
        s.flag((0, y + .08, h - .02), .22, .42, .14, 'flag_red', d=(.35, 1, 0), r=.012, tip=None)
    s.flag((.78, 2.95, z1), 1.75, .92, .92, 'flag_su', d=(.25, 1, 0), r=.028)
    s.flag((-.78, 2.95, z1), 1.35, .5, .5, 'flag_blue', d=(-.1, 1, 0)); s.flag((.8, -2.95, z1), 1.0, .42, .42, 'flag_red', d=(.1, 1, 0)); s.flag((-.8, -2.95, z1), 1.0, .42, .42, 'flag_red', d=(-.1, 1, 0))
    for i in range(8):
        for sd in (1, -1): s.oar((sd * 1.02, lerp(-2.05, 2.1, i / 7), .50), sd, L=1.05, drop=.62)
    return s.resize(*PANOK)

def turtle():
    s = Ship('거북선'); korean_hull(s, 1.36)
    # 위에서도 옆에서도 둥글게: 폭과 높이가 모두 타원을 따른다(사용자 2026-12-27 「거북선 더 둥근 느낌 안되나?」)
    el = lambda y: math.sqrt(1 - ((y - .05) / 3.72) ** 2); W = lambda y: 2.18 * el(y)
    ys = [-3.15, -2.75, -2.1, -1.15, 0, 1.15, 2.1, 2.8, 3.25]; H = [(W(y), y) for y in ys]; z0, z1 = .60, 1.08
    for i in range(7): y = lerp(-2.0, 1.95, i / 6); s.box((-W(y) - .10, y - .045, z0 - .07), (W(y) + .10, y + .045, z0 + .02), 'wood_trim')
    s.floor(H, z0, 'wood_trim', up=-1); s.wall(H, z0, z1, 'panel_k', seg=.60, cap='paint_red')
    for i in range(4):       # 양쪽 합쳐 8문(사용자 2026-12-27 「양쪽 합쳐서 8개정도로」)
        y = lerp(-1.65, 1.45, i / 3)
        for sd in (1, -1): s.cannon((sd * (W(y) - .10), y, .845), (sd, 0, .05), **GUN)
    for x in (-.72, .72): s.cannon((x, -3.05, .845), (0, -1, .04), **GUN)
    # 개판(거북 등): 줄마다 반폭·높이, 앞뒤로 좁아짐
    prof = [(1.0, 0), (.95, .36), (.81, .68), (.59, .94), (.33, 1.10), (.08, 1.16)]; J = len(prof) - 1
    st = [(y, W(y), 1.34 * el(y) ** 1.1) for y in ys]
    P = lambda i, j, sd: V((sd * st[i][1] * prof[j][0] * 1.03, st[i][0], z1 + prof[j][1] * st[i][2]))
    for sd in (1, -1):
        for i in range(len(st) - 1):
            g = 0
            for j in range(J):
                q = [P(i, j, sd), P(i + 1, j, sd), P(i + 1, j + 1, sd), P(i, j + 1, sd)]; L = (P(4, j + 1, sd) - P(4, j, sd)).length
                s.face(q, 'turtle', [(q[0].y / 2.0, g), (q[1].y / 2.0, g), (q[2].y / 2.0, g + L / 2.0), (q[3].y / 2.0, g + L / 2.0)], out=(sd, 0, .8)); g += L / 2.0
    for i in range(len(st) - 1): s.face([P(i, J, 1), P(i + 1, J, 1), P(i + 1, J, -1), P(i, J, -1)], 'wood_deck', out=(0, 0, 1))      # 등마루 좁은 길
    for i, o in ((0, -1), (len(st) - 1, 1)):
        for j in range(J): s.face([P(i, j, 1), P(i, j + 1, 1), P(i, j + 1, -1), P(i, j, -1)], 'wood_hull', out=(0, o, 0))
        a = [P(i, j, sd) for sd, js in ((1, range(J + 1)), (-1, range(J, -1, -1))) for j in js]
        for p, q in zip(a, a[1:]): s.beam(p, q, .035, 'paint_red', n=3)
    # 쇠못(칼송곳): 등마루 길과 가로 길은 비움
    def surf(sd, y, j, u):
        i = next(k for k in range(len(st) - 1) if y <= st[k + 1][0]); t = (y - st[i][0]) / (st[i + 1][0] - st[i][0])
        a, b, c, d = P(i, j, sd), P(i + 1, j, sd), P(i + 1, j + 1, sd), P(i, j + 1, sd); lo, hi = a.lerp(b, t), d.lerp(c, t)
        n = (b - a).cross(d - a).normalized(); n = n if n.z > 0 else -n
        return lo.lerp(hi, u), n
    for j, u, off, m in ((0, .6, 0, 10), (1, .55, .5, 9), (2, .55, 0, 9), (3, .55, .5, 8), (4, .4, 0, 8)):
        for k in range(m):
            y = lerp(-2.75, 2.8, (k + .25 + off * .5) / m)
            if abs(y) < .16: continue
            for sd in (1, -1):
                p, n = surf(sd, y, j, u); s.tube([p - n * .01, p + n * .27 + V((0, 0, .05))], [.052, 0], 'iron', n=3)
    # 용머리: 목 뿌리에서 1.4배로 키운다
    n0 = len(s.v)
    N = [(0, -2.95, 1.12), (0, -3.35, 1.25), (0, -3.62, 1.52), (0, -3.78, 1.80)]
    s.tube(N, [.27, .24, .20, .20], 'paint_green', n=6, spin=math.pi / 6, cap1=True)
    for a, b in zip(N, N[1:]):                                      # 목 갈기
        m = (V(a) + V(b)) / 2 + V((0, .17, .15)); s.tube([m, m + V((0, .16, .17))], [.07, 0], 'paint_red', n=3)
    s.tube([(0, -3.58, 1.92), (0, -3.90, 1.96), (0, -4.22, 1.90), (0, -4.46, 1.88)], [.19, .23, .16, .13], 'paint_green', n=6, cap0=True, squash=.72, spin=math.pi / 6)   # 위턱
    s.tube([(0, -3.75, 1.72), (0, -4.08, 1.63), (0, -4.34, 1.58)], [.16, .14, .09], 'paint_green', n=6, squash=.45, spin=math.pi / 6)      # 아래턱
    s.tube([(0, -3.85, 1.74), (0, -4.30, 1.72)], [.11, .06], 'paint_red', n=4, squash=.4)                                                   # 혀(포구 자리)
    for sd in (1, -1):
        s.tube([(sd * .11, -3.70, 2.04), (sd * .20, -3.45, 2.24), (sd * .22, -3.22, 2.27)], [.05, .035, 0], 'gold', n=4)                     # 뿔
        s.tube([(sd * .15, -4.02, 2.05), (sd * .21, -4.05, 2.09)], [.065, .03], 'gold', n=5)                                               # 눈
        s.tube([(sd * .17, -3.68, 1.88), (sd * .38, -3.50, 1.98)], [.08, 0], 'paint_red', n=3)                                             # 귀
        s.tube([(sd * .09, -4.40, 1.82), (sd * .10, -4.42, 1.68)], [.028, 0], 'plaster', n=3)                                              # 이
        s.tube([(sd * .08, -4.42, 1.99), (sd * .08, -4.47, 2.05)], [.04, .02], 'gold', n=4)                                                 # 코
    root = V((0, -2.95, 1.12)); s.v[n0:] = [root + V(((p[0]) * 1.5, (p[1] - root.y) * 1.22, (p[2] - root.z) * 1.4)) for p in s.v[n0:]]
    # 꼬리와 기
    s.tube([(0, 3.05, 1.28), (0, 3.55, 1.24), (0, 3.95, 1.48), (0, 4.20, 1.92)], [.26, .20, .12, 0], 'paint_green', n=6)
    s.flag((.42, 2.45, z1 + .80), 1.35, .80, .64, 'flag_red', d=(.2, 1, 0), r=.022); s.flag((-.42, 2.45, z1 + .80), 1.15, .66, .52, 'flag_blue', d=(-.1, 1, 0), r=.02)
    for i in range(7):       # 한쪽 7개(사용자 2026-12-27 「거북선 노 개수를 좀 줄여주고」). 9개를 넘기면 둘이 한 뼈를 써서 뿌리가 12 cm 넘게 미끄러진다
        for sd in (1, -1): s.oar((sd * 1.38, lerp(-1.95, 2.0, i / 6), .50), sd, L=1.75, drop=.42)
    return s.resize(*TURTLE)
