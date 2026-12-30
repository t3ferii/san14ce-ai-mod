"""육지 부대 네 가지. 크기의 본 = 원작 투석대(폭 2.1, 길이 4.5, 높이 4.8 m)와 정란(높이 5.7)(사용자 2026-12-27 「투석대 정란 충차 정도면 눈에 띄거든 … 높이좀 높여주고」).
부대 하나에 이 모형 셋이 삼각형으로 선다(뒤 둘의 사이 4.5 m). 그래서 몸의 폭은 2.6 m 안쪽으로 둔다. 실물 크기로 만들고 끝에 키운다."""
from troop_lib import *

def horse(s, armour, trim, hide, hoof='dark', mask='iron', plume='plume_red', hem='gold'):
    """갑옷 입힌 말. 등 높이 1.55"""
    for x, y, ph in ((.24, -.62, 0), (-.24, -.62, math.pi), (.25, .68, math.pi), (-.25, .68, 0)): s.bone_leg(x, y, .86, .085, hide, hoof, ph)
    # 말갑옷: 등에서 무릎까지 내려오는 종 모양
    P = [(0, 1), (.42, .955), (.80, .76), (.98, .42), (1.08, 0)]; half = P + [(-x, z) for x, z in reversed(P[1:])]
    K = [(-1.02, .20, .98, 1.30), (-.92, .37, .72, 1.50), (-.55, .44, .60, 1.60), (0, .45, .58, 1.55), (.55, .47, .58, 1.60), (.92, .40, .62, 1.55), (1.08, .22, .82, 1.32)]
    s.loft([[(x * w, y, lerp(lo, hi, z)) for x, z in half] for y, w, lo, hi in K], armour, closed=False, cap0=armour, cap1=armour, scale=.62)
    for (y0, w0, l0, _), (y1, w1, l1, _) in zip(K, K[1:]):
        for sd in (1, -1): a, b = V((sd * w0 * 1.09, y0, l0)), V((sd * w1 * 1.09, y1, l1)); s.face([a, b, b + V((0, 0, .075)), a + V((0, 0, .075))], trim, out=(sd, 0, 0)); s.face([(0, y0, l0 + .1), (0, y1, l1 + .1), b, a], 'dark', out=(0, 0, -1))
    # 목과 머리
    N = [(-.80, 1.22, .27, .36), (-1.00, 1.56, .22, .27), (-1.16, 1.88, .16, .20), (-1.20, 2.10, .12, .14)]
    s.loft([[(w * math.cos(2 * math.pi * i / 8), y - d * math.sin(2 * math.pi * i / 8) * .8, z - d * math.sin(2 * math.pi * i / 8) * .55) for i in range(8)] for y, z, w, d in N], armour, scale=.55)
    H = [(-1.04, 2.12, .13, .18), (-1.24, 2.07, .165, .225), (-1.46, 1.88, .125, .175), (-1.62, 1.74, .115, .135)]
    s.loft([[(w * math.cos(2 * math.pi * i / 8), y + d * math.sin(2 * math.pi * i / 8) * .62, z + d * math.sin(2 * math.pi * i / 8) * .78) for i in range(8)] for y, z, w, d in H], mask, cap0=mask, cap1='dark', scale=.5)
    for sd in (1, -1): s.tube([(sd * .08, -1.12, 2.18), (sd * .10, -1.12, 2.40)], [.05, .005], hide, n=4); s.box((sd * .155 - .014, -1.34, 2.06), (sd * .155 + .014, -1.25, 2.13), 'dark')
    s.tube([(0, -1.20, 2.22), (0, -1.20, 2.42), (0, -1.06, 2.66)], [.03, .075, .01], plume, n=5)
    for i in range(4): y, z = lerp(-1.00, -.70, i / 3), lerp(2.16, 1.66, i / 3); s.tube([(0, y, z - .06), (0, y + .13, z + .10)], [.075, .02], 'mane', n=4)
    s.tube([(0, 1.00, 1.46), (0, 1.20, 1.36), (0, 1.30, 1.02), (0, 1.28, .62)], [.05, .075, .10, .012], 'mane', n=6)
    # 안장
    s.body([(-.36, 1.60, .20, .10), (-.30, 1.66, .27, .14), (.0, 1.60, .29, .10), (.34, 1.68, .29, .15), (.42, 1.62, .18, .10)], 'cloth_red', n=8, cap0='gold', cap1='gold')

def goguryeo():
    """고구려 개마무사: 쇠 미늘, 붉은 깃 투구, 긴 삭, 말 엉덩이에 꽂은 깃대(고분 벽화)"""
    s = Troop('개마무사'); horse(s, 'lam_iron', 'cloth_red', 'horse_brown', mask='iron', plume='plume_red')
    s.man((0, .02, 1.66), 1.08, coat='lam_iron', helm='iron', plume='plume_red', seat=True, hands=((.40, -.44, .40), (.16, -.60, .62)))
    a, b = V((.46, .46, 1.66)), V((.10, -1.50, 3.86)); d = (b - a).normalized(); s.tube([a - d * .5, b], [.036, .032], 'wood_trim', n=5, cap0=True)
    s.tube([b, b + d * .10, b + d * .56], [.035, .085, .004], 'iron', n=4, squash=.45); s.tube([b - d * .16, b - d * .02], [.12, .035], 'plume_red', n=5, cap0=True)
    s._cloth([b - d * .75, b - d * .75 + V((0, .62, -.12)), b - d * .22 + V((0, .50, .10)), b - d * .22], 'cloth_red', 0, 1, n=V((1, 0, 0)))
    s.tube([(0, .92, 1.50), (0, 1.16, 1.72), (0, .98, 1.98), (0, 1.12, 2.24)], [.03, .03, .03, .03], 'iron', n=4)
    s.pennon((0, 1.12, 2.2), 1.52, .80, .80, 'flag_gogu', d=(.18, 1, 0))
    return s.resize(1.62, 1.50, 1.50).ground()

def baekje():
    """백제 명광개 철기: 황칠 갑옷과 가슴의 둥근 쇠거울, 검은 옻칠 말갑옷, 치켜든 고리자루 큰칼"""
    s = Troop('백제철기'); horse(s, 'lam_black', 'gold', 'horse_white', mask='gold', plume='plume_white')
    s.man((0, .02, 1.66), 1.08, coat='lam_gold', skirt='lam_gold', helm='gold', plume='plume_white', cape='cloth_blue', seat=True, hands=((.46, -.26, 1.02), (-.30, -.50, .38)))
    for sd in (1, -1): c = V((sd * .125, -.19, 2.17)); s.tube([c, c + V((0, -.03, .01))], [.105, .10], 'lacquer_red', n=8); s.tube([c, c + V((0, -.045, .012))], [.092, .08], 'silver', n=8)
    h = V((.50, -.28, 2.76)); d = V((.10, -.34, 1)).normalized(); s.tube([h - d * .30, h + d * .06], [.032, .032], 'dark', n=5); R = [h - d * .38 + V((0, math.cos(k * math.pi / 3) * .09, math.sin(k * math.pi / 3) * .09)) for k in range(7)]; s.tube(R, [.02] * 7, 'gold', n=3)
    s.tube([h + d * .05, h + d * .10], [.085, .085], 'gold', n=6, cap0=True); s.tube([h + d * .10, h + d * 1.10, h + d * 1.32], [.075, .07, .004], 'plume_white', n=4, squash=.28, spin=math.pi / 4)
    s.tube([(-.34, .62, 1.50), (-.34, .66, 1.72)], [.05, .05], 'gold', n=5); s.pennon((-.34, .66, 1.6), 2.30, .84, .92, 'flag_baek', d=(-.15, 1, 0))
    s.tube([(-.50, -.36, 1.98), (-.56, -.36, 1.98)], [.33, .30], 'lacquer_red', n=10, cap0=True); s.tube([(-.55, -.36, 1.98), (-.63, -.36, 1.98)], [.10, .04], 'gold', n=6)
    return s.resize(1.62, 1.50, 1.50).ground()

def silla():
    """신라 노당: 수레에 얹은 큰 쇠뇌(삼국사기 직관지 사설당의 노당)와 군사 둘"""
    s = Troop('신라노당')
    for y in (-1.15, 1.15):
        for sd in (1, -1):
            with s.limb('wheel', (sd * .98, y, .52)):
                x0, x1 = sd * .92, sd * 1.05; ring = lambda x, r: [(x, y + r * math.cos(2 * math.pi * k / 12), .52 + r * math.sin(2 * math.pi * k / 12)) for k in range(12)]
                A, B, C, D = ring(x0, .40), ring(x0, .52), ring(x1, .52), ring(x1, .40); hub = V((sd * .985, y, .52))
                for k in range(12):
                    j = (k + 1) % 12; r = (V(B[k]) + V(B[j])) / 2 - hub; r.x = 0
                    for q, o in (((A[k], A[j], B[j], B[k]), (-sd, 0, 0)), ((D[k], D[j], C[j], C[k]), (sd, 0, 0)), ((B[k], B[j], C[j], C[k]), r), ((A[k], A[j], D[j], D[k]), -r)): s.face(q, 'wood_trim', out=o, scale=.5)
                s.tube([(x0, y, .52), (sd * 1.12, y, .52)], [.11, .08], 'gold', n=6)
                for k in range(3): c, q = math.cos(k * math.pi / 3), math.sin(k * math.pi / 3); s.beam((sd * .985, y - .42 * c, .52 - .42 * q), (sd * .985, y + .42 * c, .52 + .42 * q), .04, 'wood_pale')
    s.beam((-.95, -1.15, .52), (.95, -1.15, .52), .06, 'wood_trim'); s.beam((-.95, 1.15, .52), (.95, 1.15, .52), .06, 'wood_trim')
    s.box((-.80, -1.75, .60), (.80, 1.95, .78), 'wood_hull', top='wood_deck')
    # 앞 방패판과 옆 난간
    s.box((-.82, -1.84, .78), (.82, -1.72, 1.46), 'paint_green'); s.box((-.86, -1.87, 1.42), (.86, -1.69, 1.52), 'gold'); s.tube([(0, -1.83, 1.12), (0, -1.92, 1.12)], [.24, .16], 'gold', n=8)
    for sd in (1, -1): s.box((sd * .78 - .04, -1.72, .78), (sd * .78 + .04, .55, 1.08), 'paint_green')
    # 쇠뇌를 받치는 틀
    for sd in (1, -1): s.beam((sd * .52, -.95, .78), (sd * .20, -.55, 2.16), .07, 'wood_trim'); s.beam((sd * .52, .35, .78), (sd * .20, -.30, 2.02), .07, 'wood_trim')
    s.beam((-.32, -.46, 2.08), (.32, -.46, 2.08), .09, 'gold')
    o, d = V((0, -.45, 2.24)), V((0, -1, .42)).normalized(); up = V((0, .42, 1)).normalized(); at = lambda x, t, u=0: o + V((x, 0, 0)) + d * t + up * u
    def bar(t0, t1, w, u0, u1, m):
        q = [at(sx * w, t, u) for t in (t0, t1) for sx, u in ((-1, u0), (1, u0), (1, u1), (-1, u1))]; c = sum(q, V()) / 8
        for f in ((0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)): p = [q[i] for i in f]; s.face(p, m, out=sum(p, V()) / 4 - c)
    bar(-1.45, 1.35, .15, -.10, .10, 'wood_hull'); bar(-1.40, 1.30, .05, .10, .13, 'gold'); bar(.92, 1.22, .26, -.14, .16, 'gold')
    for sd in (1, -1):   # 활: 앞에서 뒤로 휜다
        s.tube([at(sd * .10, 1.12), at(sd * .62, 1.10), at(sd * 1.14, .78), at(sd * 1.42, .30), at(sd * 1.50, .22)], [.12, .115, .085, .05, .02], 'lacquer_red', n=6, squash=.8); s.tube([at(sd * 1.42, .30, .02), at(0, -.62, .15)], [.018, .018], 'plume_white', n=3)
        s.tube([at(sd * .60, 1.09), at(sd * .72, 1.05)], [.135, .13], 'gold', n=6, cap0=True)
    s.tube([at(0, -.62, .19), at(0, 1.62, .19)], [.05, .045], 'wood_pale', n=5, cap0=True); s.tube([at(0, 1.60, .19), at(0, 1.70, .19), at(0, 2.14, .19)], [.05, .13, .004], 'iron', n=4)
    for a in (0, 1, 2): c, q = math.cos(a * 2.094 + 1.57), math.sin(a * 2.094 + 1.57); s.both([at(0, -.60, .19), at(0, -.15, .19), at(c * .17, -.30, .19 + q * .17), at(c * .17, -.60, .19 + q * .17)], 'cloth_red')
    s.tube([at(-.42, -1.12), at(.42, -1.12)], [.10, .10], 'wood_trim', n=6, cap0=True)
    for sd in (1, -1): s.beam(at(sd * .40, -1.12, -.26), at(sd * .40, -1.12, .26), .03, 'gold')
    s.man((.44, 1.10, 1.60), 1.04, coat='lam_silla', helm='iron', plume='plume_green', trouser='cloth_teal', hands=((.10, -.46, .42), (-.30, -.44, .44)))
    s.man((-.46, 1.42, 1.60), 1.04, coat='lam_silla', helm='iron', plume='plume_green', trouser='cloth_teal', hands=((.24, -.44, .50), (-.36, -.30, .92)))
    s.pennon((.70, 1.84, .78), 3.42, .92, 1.0, 'flag_silla', d=(.12, 1, 0), r=.036); s.pennon((-.70, 1.84, .78), 2.7, .56, .56, 'flag_silla', d=(-.12, 1, 0))
    return s.resize(1.12, 1.16, 1.34).ground()

def nanman():
    """남만 코끼리병: 원작 코끼리(가마가 없음)와 같은 덩치에 덮개, 짚 지붕 가마, 군사 셋"""
    s = Troop('남만코끼리')
    for x, y, ph in ((.50, -.92, 0), (-.50, -.92, math.pi), (.52, .98, math.pi), (-.52, .98, 0)): s.bone_leg(x, y, 1.42, .235, 'elephant', 'elephant', ph, bend=.03, sole=1.0); 
    s.body([(1.62, 2.02, .22, .30), (1.46, 2.02, .58, .66), (.95, 2.06, .84, .86), (.1, 2.06, .92, .90), (-.75, 2.10, .82, .82), (-1.25, 2.22, .52, .60)], 'elephant', n=10, cap0='elephant', scale=.9)
    s.body([(-1.05, 2.44, .50, .56), (-1.45, 2.62, .56, .60), (-1.86, 2.56, .44, .50), (-2.10, 2.36, .26, .32)], 'elephant', n=8, cap1='elephant', scale=.9)
    s.tube([(0, -2.00, 2.34), (0, -2.38, 1.92), (0, -2.46, 1.30), (0, -2.58, .84), (0, -2.90, .74), (0, -3.04, .98)], [.26, .215, .165, .125, .10, .07], 'elephant', n=6, scale=.6)
    for sd in (1, -1):
        s.tube([(sd * .27, -1.92, 2.12), (sd * .36, -2.36, 1.78), (sd * .38, -2.86, 1.78), (sd * .32, -3.16, 2.04)], [.085, .08, .06, .008], 'ivory', n=6); s.tube([(sd * .355, -2.34, 1.79), (sd * .37, -2.48, 1.77)], [.10, .095], 'gold', n=6, cap0=True)
        E = [V(q) for q in ((sd * .50, -1.50, 3.02), (sd * .98, -1.44, 3.16), (sd * 1.34, -1.26, 2.76), (sd * 1.20, -1.30, 2.10), (sd * .74, -1.52, 1.78), (sd * .50, -1.56, 2.24))]; c = V((sd * .84, -1.56, 2.50))
        for i in range(6):
            a, b = E[i], E[(i + 1) % 6]; s.face([a, b, c], 'elephant', out=(sd * .3, -1, 0)); s.face([a + V((0, .03, 0)), b + V((0, .03, 0)), c + V((0, .03, 0))], 'elephant', out=(-sd * .3, 1, 0))
        s.box((sd * .47 - .03, -1.86, 2.60), (sd * .47 + .03, -1.76, 2.69), 'dark')
    s.tube([(0, 1.60, 2.20), (0, 1.84, 1.70), (0, 1.86, 1.06)], [.07, .045, .03], 'elephant', n=5); s.tube([(0, 1.86, 1.10), (0, 1.88, .84)], [.03, .08], 'mane', n=5)
    # 이마 덮개, 등 덮개
    s.loft([[(-.36, -1.48, 3.235), (0, -1.48, 3.28), (.36, -1.48, 3.235)], [(-.33, -1.88, 3.04), (0, -1.90, 3.10), (.33, -1.88, 3.04)], [(-.12, -2.12, 2.66), (0, -2.14, 2.72), (.12, -2.12, 2.66)]], 'cloth_red', closed=False); s.tube([(0, -1.93, 2.98), (0, -2.00, 3.00)], [.13, .08], 'gold', n=8)
    arc = [(-1.10, 1.36), (-1.04, 2.05), (-.82, 2.62), (-.42, 2.98), (0, 3.04), (.42, 2.98), (.82, 2.62), (1.04, 2.05), (1.10, 1.36)]; ys = (-.72, .10, .98)
    for a, b in zip(ys, ys[1:]):
        for i in range(8): (x0, z0), (x1, z1) = arc[i], arc[i + 1]; v = lambda k: abs(k - 4) / 4; u = lambda y: (y + .72) / 1.70; s.face([(x0, a, z0), (x1, a, z1), (x1, b, z1), (x0, b, z0)], 'drape_nan', [(u(a), 1 - .96 * v(i) if 0 else .02 + .96 * (1 - v(i))), (u(a), .02 + .96 * (1 - v(i + 1))), (u(b), .02 + .96 * (1 - v(i + 1))), (u(b), .02 + .96 * (1 - v(i)))], out=((x0 + x1) / 2, 0, (z0 + z1) / 2 - 1.9))
    # 가마: 난간, 기둥 넷, 짚 지붕
    z = 3.04; s.box((-.82, -.70, z), (.82, .98, z + .10), 'wood_trim', top='wood_deck')
    for sd in (1, -1): s.box((sd * .80 - .05, -.70, z + .10), (sd * .80 + .05, .98, z + .58), 'tiger'); s.tube([(sd * .86, .14, z + .36), (sd * .93, .14, z + .36)], [.27, .20], 'lacquer_red', n=8); s.tube([(sd * .92, .14, z + .36), (sd * .98, .14, z + .36)], [.09, .05], 'gold', n=6)
    s.box((-.80, -.74, z + .10), (.80, -.66, z + .50), 'tiger'); s.box((-.80, .94, z + .10), (.80, 1.02, z + .58), 'tiger')
    for x in (-.74, .74):
        for y in (-.62, .90): s.beam((x, y, z + .1), (x, y, z + 1.80), .055, 'lacquer_red')
    s.roof((0, .14, z + 1.74), 1.16, 1.18, .74, .34, mat='thatch', lift=.10, ridge_mat='gold')
    for sd in (1, -1): s.tube([(0, .14 + sd * .36, z + 2.46), (0, .14 + sd * .62, z + 2.86)], [.055, .006], 'ivory', n=5)
    kw = dict(skin='skin_dark', trouser='cloth_brown', collar=False, hat='band'); s.man((.34, -.28, z + .86), .96, coat='tiger', helm='gold', plume='plume_red', hands=((.34, -.46, .56), (-.24, -.50, .40)), **kw); s.man((-.34, .52, z + .86), .96, coat='cloth_red', helm='gold', plume='plume_green', hands=((.30, -.30, .72), (-.40, -.34, .60)), **kw)
    s.man((0, -1.12, 3.06), .94, coat='tiger', helm='gold', plume='plume_red', seat=True, hands=((.34, -.36, .52), (-.30, -.42, .30)), wide=.44, **kw)
    a, b = V((.70, .10, z + .98)), V((.86, -1.30, z + 2.0)); d = (b - a).normalized(); s.tube([a - d * .35, b], [.034, .03], 'wood_pale', n=5, cap0=True); s.tube([b, b + d * .1, b + d * .46], [.03, .085, .004], 'iron', n=4, squash=.4)
    s.pennon((-.74, 1.06, z), 3.55, 1.0, 1.05, 'flag_nan', d=(-.10, 1, 0), r=.036)
    return s.resize(1.02, .94, 1.0).ground()

ALL = dict(gogu=goguryeo, baek=baekje, silla=silla, nan=nanman)
