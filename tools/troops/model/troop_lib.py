"""육지 부대 모형을 조립하는 도구. 배의 ship_lib을 그대로 쓰고(고치지 않는다) 몸통·다리·사람만 더한다. 앞 = -Y, 땅 = z 0, 단위 m.
움직이는 것(다리, 바퀴)은 limb으로 만든다: 마디마다 축의 자리를 기록하고, 뒤 단계가 뼈 하나씩을 준다(누선의 노 뼈 18개 안쪽)."""
import os, sys
os.environ.setdefault('SHIP_ROOT', r'C:\SAN14Dev\육지부대_모델')
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'ships', 'model'))
import ship_lib
from ship_lib import *
from contextlib import contextmanager
ship_lib.METAL.update(silver=(.6, .3), lam_iron=(.5, .45), lam_gold=(.6, .4), lam_silla=(.45, .5), lam_black=(.25, .4))

class Troop(Ship):
    def __init__(s, name): super().__init__(name); s.limbs = []      # (이름, 축, 자리, 종류, 걸음의 때)

    @contextmanager
    def limb(s, kind, pivot, phase=0.0):
        k = f'{kind}_{len(s.limbs) + 1:02d}'; s.limbs.append([k, V(pivot), kind, phase]); old, s.cur = s.cur, k
        yield; s.cur = old

    def loft(s, rings, mat, cap0=None, cap1=None, scale=.55, closed=True):
        """rings = 점 목록들(수가 같다). 겉면은 가운데에서 바깥으로"""
        R = [[V(p) for p in r] for r in rings]; n = len(R[0]); run = 0
        for a, b in zip(R, R[1:]):
            ca, cb = sum(a, V()) / n, sum(b, V()) / n; mid = (ca + cb) / 2; L = (cb - ca).length; w = 0
            for k in range(n if closed else n - 1):
                j = (k + 1) % n; q = [a[k], a[j], b[j], b[k]]; d = ((a[j] - a[k]).length + (b[j] - b[k]).length) / 2
                uv = [(w / scale, run / scale), ((w + d) / scale, run / scale), ((w + d) / scale, (run + L) / scale), (w / scale, (run + L) / scale)]; w += d
                keep = [i for i in range(4) if (q[i] - q[i - 1]).length > 1e-5]
                if len(keep) > 2: s.face([q[i] for i in keep], mat, [uv[i] for i in keep], out=sum(q, V()) / 4 - mid)
            run += L
        if cap0: s.face(R[0], cap0, out=sum(R[0], V()) / n - sum(R[1], V()) / n)
        if cap1: s.face(R[-1], cap1, out=sum(R[-1], V()) / n - sum(R[-2], V()) / n)

    def body(s, keys, mat, n=10, **k):
        """몸통: keys = [(y, z 가운데, 반폭, 반높이)...], 앞뒤로 누운 타원들"""
        s.loft([[(hx * math.cos(2 * math.pi * i / n + math.pi / n), y, z + hz * math.sin(2 * math.pi * i / n + math.pi / n)) for i in range(n)] for y, z, hx, hz in keys], mat, **k)
    def column(s, keys, mat, n=8, **k):
        """서 있는 몸: keys = [(z, x, y, 반폭, 반두께)...] 아래에서 위로"""
        s.loft([[(x + hx * math.cos(2 * math.pi * i / n + math.pi / n), y + hy * math.sin(2 * math.pi * i / n + math.pi / n), z) for i in range(n)] for z, x, y, hx, hy in keys], mat, **k)

    def bone_leg(s, x, y, top, r, mat, hoof, phase, bend=.05, sole=1.25):
        with s.limb('leg', (x, y, top), phase):
            s.tube([(x, y, top + r * .6), (x, y - bend, top * .52), (x, y + bend * .6, top * .16)], [r * 1.35, r * .85, r * .66], mat, n=6, cap1=False, scale=.6)
            s.tube([(x, y + bend * .6, top * .17), (x, y - .01, 0)], [r * .85, r * sole], hoof, n=6, scale=.6)

    # ---- 사람: at = 엉덩이(안장이나 발판), 키의 배율 k. seat = 말 탄 자세
    def man(s, at, k=1.0, coat='lam_iron', skirt=None, helm='iron', skin='skin', plume=None, cape=None, hands=((.36, -.42, .46), (-.32, -.46, .40)), seat=False, collar=True, trouser='cloth_brown', hat='cone', wide=.52):
        a = V(at); p = lambda x, y, z: a + V((x, y, z)) * k; col = lambda K, m, **q: s.column([((a.z + z * k), a.x + x * k, a.y + y * k, hx * k, hy * k) for z, x, y, hx, hy in K], m, **q)
        skirt = skirt or coat
        if seat:
            for sd in (1, -1):
                s.tube([p(sd * .12, .02, .08), p(sd * wide, -.26, -.10), p(sd * (wide + .02), -.12, -.58)], [.17 * k, .15 * k, .10 * k], skirt, n=6, scale=.45)
                s.box(p(sd * (wide + .02) - .07, -.34, -.70), p(sd * (wide + .02) + .07, -.04, -.57), 'dark')
            col([(-.02, 0, .04, .27, .24), (.30, 0, 0, .23, .17)], skirt, scale=.45)
        else:
            for sd in (1, -1): s.tube([p(sd * .12, 0, .06), p(sd * .15, 0, -.72)], [.11 * k, .085 * k], trouser, n=5, scale=.5); s.box(p(sd * .15 - .07, -.17, -.80), p(sd * .15 + .07, .09, -.70), 'dark')
            col([(-.36, 0, 0, .31, .25), (.06, 0, 0, .22, .16), (.30, 0, 0, .23, .16)], skirt, scale=.45)
        col([(.30, 0, 0, .24, .17), (.56, 0, -.01, .28, .19), (.68, 0, 0, .19, .14)], coat, scale=.45, cap1=coat)
        s.tube([p(.0, 0, .27), p(.0, 0, .33)], [.255 * k, .255 * k], 'cloth_red' if coat != 'lam_iron' else 'dark', n=8, squash=.74, spin=math.pi / 8)
        for sd, h in zip((1, -1), hands):
            sh = p(sd * .30, 0, .58); e = p(*h); mid = (sh + e) / 2 + V((sd * .07, .04, -.12)) * k
            s.tube([sh + V((0, 0, .05)) * k, (sh * .55 + mid * .45), ], [.15 * k, .12 * k], coat, n=6, scale=.45); s.tube([(sh * .6 + mid * .4), mid, e], [.085 * k, .08 * k, .06 * k], coat if seat else trouser, n=5, scale=.45)
            s.tube([e - V((0, 0, .05)) * k, e + V((0, 0, .06)) * k], [.06 * k, .06 * k], skin, n=5, cap0=True)
        if collar:   # 목가리개: 뒤와 옆만 높이 선다. 앞은 트여 얼굴이 보인다
            ang = [math.radians(-35 + 250 * i / 6) for i in range(7)]; lo, hi = [p(.17 * math.cos(q), .02 + .16 * math.sin(q), .62) for q in ang], [p(.25 * math.cos(q), .03 + .23 * math.sin(q), .86 if 0 < i < 6 else .74) for i, q in enumerate(ang)]
            for i in range(6): q = [lo[i], lo[i + 1], hi[i + 1], hi[i]]; o = V((math.cos((ang[i] + ang[i + 1]) / 2), math.sin((ang[i] + ang[i + 1]) / 2), 0)); s.face([v + o * .004 for v in q], coat, out=o, scale=.35); s.face(q, 'dark', out=-o)
        col([(.68, 0, 0, .08, .08), (.76, 0, -.02, .115, .13), (.95, 0, -.02, .125, .14)], skin, n=7)
        if hat == 'cone':
            col([(.92, 0, .0, .165, .175), (1.00, 0, 0, .15, .16), (1.10, 0, 0, .085, .09), (1.20, 0, 0, .012, .012)], helm, n=8, scale=.4); s.box(p(-.14, -.21, .935), p(.14, -.14, .975), 'gold'); s.box(p(-.075, -.172, .845), p(-.03, -.15, .872), 'dark'); s.box(p(.03, -.172, .845), p(.075, -.15, .872), 'dark')
        elif hat == 'band': col([(.90, 0, 0, .135, .15), (.98, 0, 0, .13, .145), (1.05, 0, 0, .06, .07)], 'mane', n=7, cap1='mane'); s.tube([p(0, 0, .91), p(0, 0, .96)], [.16 * k, .16 * k], helm, n=7)
        if plume:
            t = p(0, .0, 1.17)
            for i, (dy, dz, w) in enumerate(((.20, .34, .07), (.34, .20, .06), (.05, .42, .055))): s.tube([t, t + V((0, dy * .5, dz * .8)) * k, t + V((0, dy, dz)) * k], [.03 * k, w * k, .012 * k], plume, n=4)
        if cape:
            top, low = [p(-.20, .20, .66), p(.20, .20, .66)], [p(-.42, .62, -.12), p(.42, .62, -.12)]; mid = [p(-.34, .36, .3), p(.34, .36, .3)]
            s._cloth([mid[0], mid[1], top[1], top[0]], cape, 0, 1, .5, 1, n=V((0, 1, .3))); s._cloth([low[0], low[1], mid[1], mid[0]], cape, 0, 1, 0, .5, n=V((0, 1, .3)))

    def pennon(s, base, h, w, fh, mat, lean=0.0, r=.03, pole='wood_trim', d=(0, 1, 0), tip='gold'):
        s.flag(base, h, w, fh, mat, d=d, r=r, pole=pole, wave=.09, tip=tip)

    def resize(s, x, y=None, z=None):
        super().resize(x, y, z); q = V((x, x if y is None else y, x if z is None else z))
        for l in s.limbs: l[1] = V((l[1].x * q.x, l[1].y * q.y, l[1].z * q.z))
        return s
    def ground(s):
        """땅에 붙이고 가운데를 맞춘다"""
        z = min(p.z for p in s.v); s.v = [V((p.x, p.y, p.z - z)) for p in s.v]
        for l in s.limbs: l[1].z -= z
        return s

    def build(s, loc=(0, 0, 0), smooth=38):
        s.oars = [(k, 1 if p.x >= 0 else -1, p) for k, p, *_ in s.limbs]; return super().build(loc, smooth)
    def animate(s, rig, frames=48):
        """걷기 한 번 반복: 다리는 때를 달리해 앞뒤로, 바퀴는 한 바퀴"""
        act = bpy.data.actions.new(s.name + '_걷기'); rig.animation_data_create(); rig.animation_data.action = act
        for pb in rig.pose.bones: pb.rotation_mode = 'XYZ'
        for i in range(17):
            f = frames * i / 16; a = 2 * math.pi * i / 16; b = rig.pose.bones['body']; b.location = (0, 0, .05 * abs(math.sin(a))); b.rotation_euler = (math.radians(1.2) * math.sin(2 * a), 0, 0); b.keyframe_insert('location', frame=f); b.keyframe_insert('rotation_euler', frame=f)
            for k, _, kind, ph in s.limbs:
                pb = rig.pose.bones[k]; pb.rotation_euler = (a if kind == 'wheel' else math.radians(21) * math.sin(a + ph), 0, 0); pb.keyframe_insert('rotation_euler', frame=f)
