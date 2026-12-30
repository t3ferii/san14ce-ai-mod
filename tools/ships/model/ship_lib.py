"""삼14식 가벼운 배를 조립하는 공용 도구. 뱃머리 = -Y, 물 높이 = z 0, 노마다 뼈 하나."""
import bpy, math, os
from mathutils import Vector as V, Matrix
ROOT = os.environ.get('SHIP_ROOT') or os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))))+r'\임진왜란_배모델'
TEX = os.path.join(ROOT, '질감')
METAL = {'iron': (.55, .5), 'gold': (.6, .42)}

def material(name):
    key = 'SHIP_' + name
    if key in bpy.data.materials: return bpy.data.materials[key]
    m = bpy.data.materials.new(key); m.use_backface_culling = True
    try: m.use_nodes = True
    except Exception: pass
    nt = m.node_tree; b = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
    t = nt.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(os.path.join(TEX, name + '.png'), check_existing=True); t.location = (-500, 200)
    nt.links.new(t.outputs['Color'], b.inputs['Base Color'])
    metal, rough = METAL.get(name, (0, .86)); b.inputs['Metallic'].default_value = metal; b.inputs['Roughness'].default_value = rough
    f = os.path.join(TEX, name + '_n.png')
    if os.path.exists(f):
        i = nt.nodes.new('ShaderNodeTexImage'); i.image = bpy.data.images.load(f, check_existing=True); i.image.colorspace_settings.name = 'Non-Color'; i.location = (-700, -200)
        nm = nt.nodes.new('ShaderNodeNormalMap'); nm.location = (-300, -200); nm.inputs['Strength'].default_value = .7
        nt.links.new(i.outputs['Color'], nm.inputs['Color']); nt.links.new(nm.outputs['Normal'], b.inputs['Normal'])
    return m

def lerp(a, b, t): return a + (b - a) * t
def curve(keys, t):
    """keys = [(t, 값)...] 를 부드럽게 잇는다."""
    if t <= keys[0][0]: return keys[0][1]
    for (a, x), (b, y) in zip(keys, keys[1:]):
        if t <= b: return lerp(x, y, (t - a) / (b - a))
    return keys[-1][1]

class Ship:
    def __init__(s, name):
        s.name = name; s.v = []; s.f = []; s.mat = []; s.uv = []; s.group = []; s.mats = []; s.cur = 'body'; s.oars = []

    # ---- 면 하나
    def face(s, pts, mat, uv=None, out=None, scale=1.2, turn=False):
        p = [V(q) for q in pts]
        n = V((0, 0, 0))
        for i in range(len(p)): n += (p[i] - p[0]).cross(p[(i + 1) % len(p)] - p[0])
        if n.length < 1e-9: return
        n.normalize()
        if out is not None and n.dot(V(out)) < 0:
            p.reverse(); n = -n
            if uv: uv = list(reversed(uv))
        if uv is None:
            # 판자결(U)은 면의 긴 수평 방향을 따른다
            u = V((0, 1, 0)) - n * n.y
            if u.length < .35: u = V((1, 0, 0)) - n * n.x
            u.normalize(); w = n.cross(u)
            if turn: u, w = w, u
            uv = [(q.dot(u) / scale, q.dot(w) / scale) for q in p]
        if mat not in s.mats: s.mats.append(mat)
        b = len(s.v); s.v += p; s.f.append(list(range(b, b + len(p)))); s.mat.append(s.mats.index(mat)); s.uv.append(uv); s.group += [s.cur] * len(p)

    def both(s, pts, mat, uv=None, **k):
        """얇은 천·판: 앞뒤 두 장"""
        p = [V(q) for q in pts]; n = (p[1] - p[0]).cross(p[2] - p[0]).normalized() * .0008
        s.face([q + n for q in p], mat, uv, out=n, **k); s.face([q - n for q in p], mat, uv, out=-n, **k)

    # ---- 덩어리
    def box(s, lo, hi, mat, skip='', top=None, **k):
        a, b = V(lo), V(hi); c = lambda i, j, l: ((a, b)[i].x, (a, b)[j].y, (a, b)[l].z)
        F = {'-x': ((0,0,0),(0,1,0),(0,1,1),(0,0,1)), '+x': ((1,0,0),(1,1,0),(1,1,1),(1,0,1)), '-y': ((0,0,0),(1,0,0),(1,0,1),(0,0,1)),
             '+y': ((0,1,0),(1,1,0),(1,1,1),(0,1,1)), '-z': ((0,0,0),(1,0,0),(1,1,0),(0,1,0)), '+z': ((0,0,1),(1,0,1),(1,1,1),(0,1,1))}
        for d, q in F.items():
            if d in skip.split(): continue
            o = V((0, 0, 0)); o['xyz'.index(d[1])] = -1 if d[0] == '-' else 1
            s.face([c(*t) for t in q], top if (top and d == '+z') else mat, out=o, **k)

    def tube(s, pts, radii, mat, n=5, cap0=False, cap1=True, squash=1.0, spin=0.0, scale=.8, vs=1.0):
        """점을 따라 굵기가 바뀌는 대롱"""
        p = [V(q) for q in pts]; rings = []
        for i, q in enumerate(p):
            d = (p[min(i + 1, len(p) - 1)] - p[max(i - 1, 0)]).normalized()
            side = d.cross(V((0, 0, 1)))
            if side.length < .05: side = V((1, 0, 0))
            side.normalize(); up = side.cross(d); r = radii[i]
            rings.append([q + side * math.cos(2 * math.pi * k / n + spin) * r + up * math.sin(2 * math.pi * k / n + spin) * r * squash for k in range(n)])
        run = 0
        for i in range(len(p) - 1):
            L = (p[i + 1] - p[i]).length; mid = (p[i] + p[i + 1]) / 2
            for k in range(n):
                q = [rings[i][k], rings[i][(k + 1) % n], rings[i + 1][(k + 1) % n], rings[i + 1][k]]
                uv = [(run / scale, k / n * vs + .02), (run / scale, (k + 1) / n * vs + .02), ((run + L) / scale, (k + 1) / n * vs + .02), ((run + L) / scale, k / n * vs + .02)]
                if radii[i + 1] < 1e-4: q = q[:2] + [p[i + 1]]; uv = uv[:3]
                s.face(q, mat, uv, out=sum(q, V()) / len(q) - mid)
            run += L
        if cap0: s.face(rings[0], mat, out=p[0] - p[1])
        if cap1 and radii[-1] > 1e-4: s.face(rings[-1], mat, out=p[-1] - p[-2])

    def beam(s, a, b, w, mat, n=4): s.tube([a, b], [w, w], mat, n=n, cap0=True, spin=math.pi / 4 if n == 4 else 0)

    def cannon(s, at, d, L=.34, r=.055, mat='iron', rim=1.08):
        a = V(at); d = V(d).normalized()
        s.tube([a, a + d * L * .82, a + d * L], [r, r * .82, r * rim], mat, n=6)
        # 포구는 검은 면
        side = d.cross(V((0, 0, 1))).normalized(); up = side.cross(d)
        s.face([a + d * L * 1.004 + side * math.cos(k * math.pi / 3) * r * rim * .8 + up * math.sin(k * math.pi / 3) * r * rim * .8 for k in range(6)], 'dark', out=d)

    # ---- 선체: rows = 아래에서 위로 줄마다 함수 t -> (반폭, y, z)
    def hull(s, rows, n, mat, trim, deck=None, bow_flat=True, stern_flat=True, bow_mat=None):
        P = [[V(r(i / n)) for i in range(n + 1)] for r in rows]; m = lambda q: V((-q.x, q.y, q.z))
        for a, b in zip(P, P[1:]):
            for i in range(n):
                q = [a[i], a[i + 1], b[i + 1], b[i]]; mid = sum(q, V()) / 4
                o = V((1, 0, -.35)) if mid.x > .02 else V((1, 0, 0))
                L = [(p.y / 1.2, (p - V((0, p.y, 0))).length / 1.2) for p in q]
                s.face(q, mat, L, out=o); s.face([m(p) for p in q], mat, L, out=(-o.x, 0, o.z))
        for i in range(n): s.face([P[0][i], P[0][i + 1], m(P[0][i + 1]), m(P[0][i])], mat, out=(0, 0, -1))
        for flag, i, o in ((bow_flat, 0, -1), (stern_flat, n, 1)):
            if flag:
                for a, b in zip(P, P[1:]): s.face([a[i], b[i], m(b[i]), m(a[i])], bow_mat or mat, out=(0, o, -.2))
        if deck:
            for i in range(n): s.face([P[-1][i], P[-1][i + 1], m(P[-1][i + 1]), m(P[-1][i])], deck, out=(0, 0, 1))
        # 뱃전 띠
        w = .05; T = P[-1]
        for i in range(n):
            for sg in (1, -1):
                a, b = V((T[i].x * sg, T[i].y, T[i].z)), V((T[i + 1].x * sg, T[i + 1].y, T[i + 1].z)); x = V((w * sg, 0, 0)); z = V((0, 0, w))
                s.face([a + x - z, b + x - z, b + x + z, a + x + z], trim, out=(sg, 0, 0)); s.face([a + x + z, b + x + z, b - x + z, a - x + z], trim, out=(0, 0, 1)); s.face([a - x - z, b - x - z, b - x + z, a - x + z], trim, out=(-sg, 0, 0))
        return P

    # ---- 평면 다각형(오른쪽 반의 (x,y) 목록, 뱃머리→고물)을 따라 벽·갑판
    def ring(s, half): return [V((x, y, 0)) for x, y in half] + [V((-x, y, 0)) for x, y in reversed(half)]
    def wall(s, half, z0, z1, mat, seg=.55, lean=0.0, inside=None, cap=None, skip_ends=False, vr=(0, 1)):
        """판 한 칸 = 그림 한 장. lean = 위로 갈수록 안으로 드는 폭"""
        R = s.ring(half); n = len(R); c = sum(R, V()) / n
        for i in range(n):
            a, b = R[i], R[(i + 1) % n]; L = (b - a).length
            if L < 1e-4: continue
            o = (b - a).cross(V((0, 0, 1))).normalized(); o = o if o.dot((a + b) / 2 - c) > 0 else -o
            end = abs(o.y) > .9
            if end and skip_ends: continue
            k = max(1, round(L / seg)); za, zb = V((0, 0, z0)), V((0, 0, z1)); ai, bi = a - V((a.x, a.y, 0)).normalized() * lean, b - V((b.x, b.y, 0)).normalized() * lean
            s.face([a + za, b + za, bi + zb, ai + zb], mat, [(0, vr[0]), (k, vr[0]), (k, vr[1]), (0, vr[1])], out=o)
            if inside: s.face([ai - o * .05 + za, bi - o * .05 + za, bi - o * .05 + zb, ai - o * .05 + zb], inside, out=-o)
            if cap: s.face([ai + o * .03 + zb, bi + o * .03 + zb, bi - o * .07 + zb, ai - o * .07 + zb], cap, out=(0, 0, 1)); s.face([ai + o * .03 + zb - V((0, 0, .05)), bi + o * .03 + zb - V((0, 0, .05)), bi + o * .03 + zb, ai + o * .03 + zb], cap, out=o)
    def floor(s, half, z, mat, up=1):
        for (x0, y0), (x1, y1) in zip(half, half[1:]): s.face([(x0, y0, z), (x1, y1, z), (-x1, y1, z), (-x0, y0, z)], mat, out=(0, 0, up))

    # ---- 지붕
    def roof(s, c, hx, hy, h, ridge, mat='roof_tile', lift=.1, gable=0.0, under='wood_trim', ridge_mat='roof_tile', along='y'):
        """처마가 들린 지붕. ridge = 용마루 반길이, gable>0 이면 합각(위쪽 박공)"""
        c = V(c); sw = along == 'x'; hx0, hy0 = (hy, hx) if sw else (hx, hy)
        def w(x, y, z): return c + (V((y, x, z)) if sw else V((x, y, z)))
        E = [(-1, -1), (0, -1), (1, -1), (1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0)]
        ev = [w(x * hx0, y * hy0, lift if x and y else 0) for x, y in E]
        r = max(ridge, .001); mx, my, mz = hx0 * .46, lerp(hy0, r, .54), h * .40
        md = [w(x * mx, y * my, mz) for x, y in E]
        rp = lambda y: w(0, y * r, h)
        def f(q, o, t=False):
            q = [p for i, p in enumerate(q) if (p - q[i - 1]).length > 1e-5]
            n = V(o); s.face(q, mat, s._roof_uv(q, n), out=n + V((0, 0, .6)))
        dirs = [(0, -1), (0, -1), (1, 0), (1, 0), (0, 1), (0, 1), (-1, 0), (-1, 0)]
        for i in range(8):
            j = (i + 1) % 8; o = w(*dirs[i], 0) - c; f([ev[i], ev[j], md[j], md[i]], o)
            s.face([ev[i], ev[j], w(E[j][0] * hx0 * .6, E[j][1] * hy0 * .6, -.01), w(E[i][0] * hx0 * .6, E[i][1] * hy0 * .6, -.01)], under, out=(0, 0, -1))
        for sx, a, b, m in ((1, 2, 4, 3), (-1, 0, 6, 7)):
            o = w(sx, 0, 0) - c; f([md[a], md[m], rp(0), rp(-1)], o); f([md[m], md[b], rp(1), rp(0)], o)
        for sy, a, b, m in ((-1, 0, 2, 1), (1, 4, 6, 5)):
            o = w(0, sy, 0) - c
            if gable: s.face([md[a], md[m], md[b], rp(sy)], 'plaster', out=o)
            else: f([md[a], md[m], rp(sy)], o); f([md[m], md[b], rp(sy)], o)
        if ridge > .05: s.beam(w(0, -r * 1.06, h + .02), w(0, r * 1.06, h + .02), .055, ridge_mat)
        return w(0, -r, h), w(0, r, h)
    def _roof_uv(s, q, n):
        n = V((n.x, n.y, 0)).normalized(); u = V((-n.y, n.x, 0)); sc = .75
        return [(p.dot(u) / sc, (p.z * 1.25 - p.dot(n)) / sc) for p in q]

    # ---- 노·깃발·돛대
    def oar(s, root, side, L=.95, drop=.5, mat='wood_pale', sweep=0.0):
        k = f"oar_{'R' if side > 0 else 'L'}_{sum(1 for o in s.oars if (o[1] > 0) == (side > 0)) + 1:02d}"; s.oars.append((k, side, V(root))); old, s.cur = s.cur, k
        a = V(root); d = V((side * math.cos(drop), sweep, -math.sin(drop))).normalized(); b = a + d * L * .66; e = a + d * L
        s.tube([a - d * .12, b], [.024, .020], mat, n=3, cap1=False, vs=.07, scale=3)
        w = V((0, .075, 0)); s.both([b - w * .4, b + w * .4, e + w, e - w], mat, uv=[(0, .03), (0, .09), (.12, .1), (.12, .02)])
        s.cur = old
    def flag(s, base, h, w, fh, mat, d=(0, 1, 0), r=.018, pole='wood_trim', wave=.05, tip='gold'):
        b = V(base); s.tube([b, b + V((0, 0, h))], [r, r * .8], pole, n=4, cap1=False)
        if tip: s.tube([b + V((0, 0, h)), b + V((0, 0, h + .09))], [r * 1.9, 0], tip, n=4, cap0=True)
        d = V(d).normalized(); n = d.cross(V((0, 0, 1))); t = b + V((0, 0, h - .03)); K = 3
        P = [(t + d * w * i / K + n * wave * math.sin(i * 1.9), i / K) for i in range(K + 1)]
        for (p, u0), (q, u1) in zip(P, P[1:]): s._cloth([p - V((0, 0, fh)), q - V((0, 0, fh)), q, p], mat, u0, u1, n=n)
    def _cloth(s, q, mat, u0, u1, v0=0, v1=1, n=None):
        # 뒷면에서도 글자가 바로 보이게 U를 뒤집는다
        # 조각마다 같은 쪽으로 띄워야 이음새가 벌어지지 않는다
        n = n.normalized() * .0008
        if (q[1] - q[0]).cross(q[2] - q[0]).dot(n) < 0: n = -n
        s.face([p + n for p in q], mat, [(u0, v0), (u1, v0), (u1, v1), (u0, v1)], out=n)
        s.face([p - n for p in q], mat, [(1 - u0, v0), (1 - u1, v0), (1 - u1, v1), (1 - u0, v1)], out=-n)
    def sail(s, c, w, h, mat, yaw=0.0, belly=.18, nx=2, nz=4, top=1.0, rake=0.0, offset=0.0):
        """c = 아래 가운데. 앞(-Y)으로 배가 부른 돛"""
        c = V(c); X = V((math.cos(yaw), math.sin(yaw), 0)); F = V((math.sin(yaw), -math.cos(yaw), 0))
        def p(i, j):
            u, v = i / nx, j / nz; wd = w * lerp(1, top, v)
            return c + X * ((u - .5) * wd + offset * w) + F * belly * math.sin(math.pi * u * .9 + .15) * math.sin(math.pi * (v * .8 + .1)) + V((0, 0, h * v + rake * (u - .5) * v))
        for i in range(nx):
            for j in range(nz): s._cloth([p(i, j), p(i + 1, j), p(i + 1, j + 1), p(i, j + 1)], mat, i / nx, (i + 1) / nx, j / nz, (j + 1) / nz, n=F)
        s.beam(p(0, nz) - X * .06, p(nx, nz) + X * .06, .03, 'wood_trim'); s.beam(p(0, 0) - X * .06, p(nx, 0) + X * .06, .03, 'wood_trim')

    def resize(s, x, y=None, z=None):
        """x = 폭, y = 길이, z = 높이의 배율. 하나만 주면 셋 다 같다"""
        k = V((x, x if y is None else y, x if z is None else z)); f = lambda p: V((p.x * k.x, p.y * k.y, p.z * k.z)); s.v = [f(p) for p in s.v]; s.oars = [(a, b, f(c)) for a, b, c in s.oars]; return s

    # ---- 블렌더 물체로
    def build(s, loc=(0, 0, 0), smooth=32):
        old = bpy.data.collections.get(s.name)
        if old:
            for o in list(old.objects): bpy.data.objects.remove(o)
            bpy.data.collections.remove(old)
        for d in (bpy.data.meshes, bpy.data.armatures, bpy.data.actions):
            for x in list(d):
                if x.users == 0 and x.name.startswith(s.name): d.remove(x)
        col = bpy.data.collections.new(s.name); bpy.context.scene.collection.children.link(col)
        me = bpy.data.meshes.new(s.name + '_mesh'); me.from_pydata([tuple(p) for p in s.v], [], s.f)
        for m in s.mats: me.materials.append(material(m))
        me.polygons.foreach_set('material_index', s.mat)
        L = me.uv_layers.new(name='UVMap'); L.data.foreach_set('uv', [c for f in s.uv for t in f for c in t])
        ob = bpy.data.objects.new(s.name + '_mesh', me); col.objects.link(ob)
        for g in dict.fromkeys(s.group):
            vg = ob.vertex_groups.new(name=g); vg.add([i for i, x in enumerate(s.group) if x == g], 1.0, 'REPLACE')
        import bmesh
        bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.triangulate(bm, faces=bm.faces[:]); bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=2e-4)
        bm.to_mesh(me); bm.free(); me.shade_smooth(); me.set_sharp_from_angle(angle=math.radians(smooth)); me.update()
        # 뼈대: root > body > 노 묶음 > 노
        ar = bpy.data.armatures.new(s.name + '_rig'); rig = bpy.data.objects.new(s.name, ar); col.objects.link(rig)
        for o in bpy.context.selected_objects: o.select_set(False)
        bpy.context.view_layer.objects.active = rig; bpy.ops.object.mode_set(mode='EDIT')
        def bone(n, h, t, p=None):
            b = ar.edit_bones.new(n); b.head = h; b.tail = t; b.roll = 0
            if p: b.parent = ar.edit_bones[p]
        bone('root', (0, 0, 0), (0, .5, 0)); bone('body', (0, 0, 0), (0, .5, 0), 'root')
        for sd, nm in ((1, 'oars_R'), (-1, 'oars_L')):
            it = [o for o in s.oars if o[1] == sd]
            if it:
                c = sum((o[2] for o in it), V()) / len(it); bone(nm, c, c + V((0, .3, 0)), 'body')
                for k, _, r in it: bone(k, r, r + V((0, .2, 0)), nm)
        bpy.ops.object.mode_set(mode='OBJECT')
        ob.parent = rig; md = ob.modifiers.new('rig', 'ARMATURE'); md.object = rig
        s.animate(rig); rig.location = loc; rig.hide_set(True)
        b = [min(p[i] for p in s.v) for i in range(3)], [max(p[i] for p in s.v) for i in range(3)]
        print(s.name, 'tris', len(me.polygons), 'verts', len(me.vertices), 'size', [round(b[1][i] - b[0][i], 2) for i in range(3)], 'min', [round(x, 2) for x in b[0]], 'oars', len(s.oars), 'mats', len(s.mats))
        return rig

    def animate(s, rig, frames=96, strokes=2):
        """노젓기 96프레임 반복(원작 배 동작과 같은 길이)"""
        act = bpy.data.actions.new(s.name + '_노젓기'); rig.animation_data_create(); rig.animation_data.action = act
        for pb in rig.pose.bones: pb.rotation_mode = 'XYZ'
        body = rig.pose.bones['body']; steps = 16
        for i in range(steps + 1):
            f = frames * i / steps; a = 2 * math.pi * i / steps
            body.rotation_euler = (math.radians(.7) * math.sin(a), math.radians(1.1) * math.sin(a + 1), 0); body.location = (0, 0, .02 * math.sin(a * 2)); body.keyframe_insert('rotation_euler', frame=f); body.keyframe_insert('location', frame=f)
            for k, sd, _ in s.oars:
                b = strokes * a; pb = rig.pose.bones[k]   # 뼈가 +Y를 보므로 X=앞뒤 축, Y=들기, Z=젓기
                pb.rotation_euler = (0, math.radians(9) * math.cos(b) * sd, math.radians(17) * math.sin(b) * sd); pb.keyframe_insert('rotation_euler', frame=f)
