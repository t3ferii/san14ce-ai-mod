"""안택선·세키부네. 안택선 = 각진 상자 뱃머리 + 총망루 + 성루, 세키부네 = 외줄 뱃머리(水押)의 뾰족하고 가는 배."""
from ship_lib import *
from panokseon import DECK, RIDGE, TALL
SIZE = 1.07     # 안택선은 만든 뒤 이만큼 키운다
ATAKE = (SIZE * 1.35, SIZE * 1.13, SIZE * TALL)   # 폭, 길이, 높이(높이는 판옥선과 같은 배율)
KEEP = dict(mat='wood_black', ridge_mat='gold')   # 안택선 성루: 검은 지붕에 금 용마루. 회색 기와의 판옥선과 갈린다(2026-12-27)
SEKI = (1.47, 1.10, 1.10)

def nobori(s, x, y, z, h=1.25, d=(0, 1, 0)): s.flag((x, y, z), h, .34, h * .72, 'nobori', d=d, r=.016, pole='wood_black', wave=.025)

def atakebune():
    s = Ship('안택선'); yb = lambda t: lerp(-3.15, 3.05, t); yt = lambda t: lerp(-3.95, 3.75, t)
    hi = lambda t: (curve([(0, .82), (.2, 1.12), (.6, 1.20), (.85, 1.08), (1, .86)], t), yt(t), curve([(0, 1.02), (.18, .68), (.45, .55), (.75, .60), (1, 1.0)], t))
    lo = lambda t: (curve([(0, .34), (.25, .46), (.6, .50), (.85, .44), (1, .34)], t), yb(t), curve([(0, .08), (.12, -.2), (.25, -.3), (.75, -.3), (.88, -.2), (1, .08)], t))
    mi = lambda t: (curve([(0, .70), (.25, .98), (.6, 1.05), (.85, .94), (1, .74)], t), lerp(yb(t), yt(t), .45), lerp(lo(t)[2], hi(t)[2], .42))
    s.hull([lo, mi, hi], 8, 'wood_black', 'wood_trim', deck='wood_trim')
    s.box((-.95, -4.06, .92), (.95, -3.90, 1.12), 'wood_trim'); s.box((-.90, 3.70, .94), (.90, 3.84, 1.08), 'wood_trim')
    s.both([(0, 3.1, -.3), (0, 3.8, -.3), (0, 4.05, .7), (0, 3.5, .7)], 'wood_trim'); s.beam((0, 3.75, .6), (0, 3.92, 1.45), .035, 'wood_trim')
    # 총망루
    H = [(1.16, -3.42), (1.54, -2.92), (1.57, 2.80), (1.32, 3.38)]; z0, za, z1 = .62, 1.30, DECK / SIZE; z2 = z1 + .40; up = z1 - 1.40; top = RIDGE / SIZE - 3.70 - up
    s.floor(H, z0, 'wood_trim', up=-1); s.wall(H, z0, za, 'panel_j', seg=.82, cap='wood_trim'); s.wall(H, za, z1, 'panel_j', seg=.82, cap='wood_trim'); s.floor(H, z1, 'wood_trim')
    s.wall(H, z1, z2, 'curtain_j', seg=1.0, inside='wood_trim', cap='wood_trim')
    for x in (-.62, 0, .62): s.cannon((x, -3.36, za + .30), (0, -1, .03), L=.46, r=.07)
    for i in range(6):
        y = lerp(-2.92, 2.80, i / 5)
        for sd in (1, -1): s.box((sd * 1.56 - .045, y - .045, z0 - .04), (sd * 1.56 + .045, y + .045, z2 + .04), 'wood_trim', skip='-z')
    # 성루 세 층(지붕 꼭대기 = RIDGE)
    Y = .75; u = lambda z: z + up + top * max(0, min(1, (z - 1.40) / 2.30))
    def story(hx, hy, a, b): s.wall([(hx, Y - hy), (hx, Y + hy)], a, b, 'wall_tower', seg=.62)
    story(.94, 1.16, z1, u(2.02)); s.roof((0, Y, u(1.99)), 1.10, 1.32, .30, .55, lift=.09, **KEEP)
    story(.66, .84, u(2.05), u(2.62)); s.roof((0, Y, u(2.59)), .82, 1.00, .28, .40, lift=.09, **KEEP)
    s.floor([(.56, Y - .70), (.56, Y + .70)], u(2.86), 'wood_deck'); s.wall([(.56, Y - .70), (.56, Y + .70)], u(2.78), u(2.96), 'paint_red', seg=.6, inside='paint_red', cap='wood_trim')
    story(.42, .54, u(2.84), RIDGE / SIZE - .44); a, b = s.roof((0, Y, RIDGE / SIZE - .46), .64, .78, .46, .50, lift=.12, gable=1, **KEEP)
    for p, o in ((a, -1), (b, 1)): s.tube([p + V((0, 0, .03)), p + V((0, o * .10, .12)), p + V((0, o * .03, .28))], [.055, .05, 0], 'gold', n=4)
    # 눕힌 돛대와 받침, 닻줄 물레
    s.tube([(0, -3.05, 1.98 + up), (0, -.62, 1.98 + up)], [.05, .075], 'wood_trim', n=6, cap0=True)
    for y in (-2.75, -1.0):
        for x in (-.16, .16): s.beam((x * 1.5, y, z1), (x * .4, y, 1.95 + up), .035, 'wood_trim')
    for x in (.50, .95): s.beam((x, -2.35, z1), (x, -2.35, z1 + .28), .035, 'wood_trim')
    s.tube([(.45, -2.35, z1 + .22), (1.0, -2.35, z1 + .22)], [.07, .07], 'wood_hull', n=6, cap0=True); s.box((-1.05, -1.9, z1), (-.55, -1.4, z1 + .07), 'wood_trim', skip='-z', top='dark')
    # 노보리와 우마지루시
    for y in (2.15, 2.55, 2.95):
        for sd in (1, -1): nobori(s, sd * 1.24, y, z1, 1.45)
    for sd in (1, -1): nobori(s, sd * 1.10, -3.05, z1, 1.2)
    s.tube([(0, 2.75, z1), (0, 2.75, 3.15 + up)], [.032, .026], 'wood_black', n=4); s.tube([(0, 2.75, 3.10 + up), (0, 2.75, 3.24 + up), (0, 2.75, 3.46 + up), (0, 2.75, 3.60 + up)], [.06, .22, .22, .06], 'gold', n=6, cap0=True)
    for i in range(14):
        for sd in (1, -1): s.oar((sd * 1.14, lerp(-2.65, 2.55, i / 13), .52), sd, L=1.0, drop=.68)
    return s.resize(*ATAKE)

def sekibune():
    """몽충·주가와 지도에서 갈리게 한다(2026-12-27): 위 = 밝은 갑판과 붉은 테, 옆 = 붉은 총망루와 노보리 줄, 앞뒤 = 문장이 든 큰 네모돛."""
    s = Ship('세키부네'); yb = lambda t: lerp(-2.75, 2.95, t); yt = lambda t: lerp(-3.95, 3.65, t)
    hi = lambda t: (curve([(0, .035), (.1, .26), (.25, .54), (.5, .72), (.8, .70), (1, .52)], t), yt(t), curve([(0, 1.30), (.12, .90), (.3, .56), (.55, .47), (.8, .56), (1, 1.02)], t))
    lo = lambda t: (curve([(0, .025), (.2, .20), (.5, .32), (.8, .30), (1, .20)], t), yb(t), curve([(0, .10), (.12, -.14), (.3, -.26), (.75, -.26), (.9, -.14), (1, .12)], t))
    mi = lambda t: (curve([(0, .03), (.1, .20), (.25, .44), (.5, .62), (.8, .59), (1, .42)], t), lerp(yb(t), yt(t), .48), lerp(lo(t)[2], hi(t)[2], .42))
    s.hull([lo, mi, hi], 10, 'wood_black', 'lacquer_red', deck='wood_pale')
    # 칼날처럼 치솟은 외줄 뱃머리(水押): 금 장식과 붉은 술
    s.tube([(0, -2.25, -.07), (0, -2.74, .08), (0, -3.40, .66), (0, -4.10, 1.42), (0, -4.62, 2.30)], [.045, .065, .09, .10, .085], 'wood_black', n=4, spin=math.pi / 4, cap0=True)
    s.tube([(0, -4.40, 1.93), (0, -4.65, 2.36)], [.125, .115], 'gold', n=4, spin=math.pi / 4, cap0=True); s.tube([(0, -4.50, 1.90), (0, -4.62, 1.15)], [.06, .13], 'flag_red', n=5)
    s.box((-.60, 3.60, .96), (.60, 3.72, 1.08), 'lacquer_red'); s.both([(0, 3.0, -.25), (0, 3.6, -.25), (0, 3.88, .72), (0, 3.4, .72)], 'wood_trim'); s.beam((0, 3.58, .6), (0, 3.74, 1.4), .03, 'wood_trim')
    # 총망루: 붉은 옻칠 방패판 + 남색 진막
    H = [(.46, -2.60), (.88, -1.55), (.96, 1.80), (.76, 2.80)]; z0, z1, z2 = .54, 1.16, 1.42
    s.floor(H, z0, 'wood_trim', up=-1); s.wall(H, z0, z1, 'panel_seki', seg=.56, cap='wood_black'); s.floor(H, z1, 'wood_pale'); s.wall(H, z1, z2, 'curtain_seki', seg=.8, inside='wood_pale', cap='lacquer_red')
    # 이물: 방패판과 가로 들보, 네 갈고리 닻 둘
    s.box((-.50, -2.70, z1 - .02), (.50, -2.63, z1 + .46), 'panel_seki', top='wood_black'); s.box((-.56, -2.74, z1 + .44), (.56, -2.59, z1 + .51), 'wood_black')
    s.box((-.62, -3.02, .84), (.62, -2.90, .96), 'lacquer_red')
    for sd in (1, -1):
        a = V((sd * .50, -2.98, .82)); s.beam(a + V((0, 0, .06)), a - V((0, 0, .36)), .022, 'iron')
        for dx, dy in ((.13, 0), (-.13, 0), (0, .13), (0, -.13)): s.tube([a - V((0, 0, .36)), a - V((-dx, -dy, .22))], [.024, 0], 'iron', n=3)
    # 고물: 가로 들보와 등롱 둘
    for y, z, w in ((3.20, .62, .62), (3.45, .80, .60)): s.box((-w, y - .05, z), (w, y + .05, z + .10), 'lacquer_red')
    for sd in (1, -1): s.beam((sd * .56, 2.88, z1), (sd * .56, 3.02, z1 + .62), .02, 'wood_black'); s.tube([(sd * .56, 3.02, z1 + .60), (sd * .56, 3.02, z1 + .66), (sd * .56, 3.02, z1 + .86), (sd * .56, 3.02, z1 + .94)], [.06, .10, .10, .04], 'plaster', n=6, cap0=True)
    # 고물 쪽 지붕칸(屋形): 붉은 기둥, 진막, 검은 지붕에 금 용마루
    Y = 1.62
    for x in (-.50, .50):
        for y in (-.70, .70): s.beam((x, Y + y, z1), (x, Y + y, z1 + .72), .035, 'lacquer_red')
    s.wall([(.50, Y - .70), (.50, Y + .70)], z1 + .28, z1 + .70, 'curtain_seki', seg=.8, inside='curtain_seki'); a, b = s.roof((0, Y, z1 + .70), .74, .98, .36, .74, mat='wood_black', lift=.06, gable=1, ridge_mat='gold')
    for p, o in ((a, -1), (b, 1)): s.tube([p + V((0, 0, .02)), p + V((0, o * .08, .10)), p + V((0, o * .02, .24))], [.05, .045, 0], 'gold', n=4)
    # 큰 네모돛 하나
    s.tube([(0, -.55, z1), (0, -.55, 4.75)], [.07, .04], 'wood_trim', n=6); s.sail((0, -.64, 1.95), 2.20, 2.45, 'sail_seki', yaw=.30, belly=.36, nx=4, nz=4, top=1.0)
    for sd in (1, -1): s.beam((0, -.55, 4.55), (sd * .84, .55, z2), .010, 'wood_trim', n=3)
    s.beam((0, -.55, 4.55), (0, -4.0, 1.42), .010, 'wood_trim', n=3); s.flag((0, -.55, 4.70), .30, .62, .20, 'flag_red', d=(.3, 1, 0), r=.012, tip=None)
    s.box((-.24, -1.95, z1), (.24, -1.5, z1 + .06), 'wood_black', skip='-z', top='dark')
    # 뱃전의 노보리 줄: 옆에서 보아 돛이 얇아질 때 이 줄이 보인다
    for y in (.35, .95, 1.55, 2.15, 2.70):
        for sd in (1, -1): s.flag((sd * (.90 if y < 2 else .78 if y > 2.5 else .86), y, z1), 1.62, .36, 1.05, 'nobori_seki', d=(0, 1, 0), r=.018, pole='wood_black', wave=.03)
    for i in range(12):
        for sd in (1, -1): s.oar((sd * .68, lerp(-1.65, 2.35, i / 11), .46), sd, L=1.30, drop=.52)
    return s.resize(*SEKI)
