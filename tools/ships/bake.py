"""배 네 척을 게임 모형의 재료로 굽는다(블렌더에서 돌린다, 2026-12-26 ships1226).

  "C:\\Program Files\\Blender Foundation\\Blender 5.3\\blender.exe" -b --factory-startup -t 4 --python tools/ships/bake.py -- [--size 1024] [이름 ...]

모델은 재질이 14~17개이고 그림을 되풀이해 붙인다. 게임 모형은 재질 3개뿐이라 배마다 그림 한 벌(색·노멀)로 합친다.
- 왼쪽과 오른쪽이 거울처럼 같은 면은 한쪽만 굽고 다른 쪽이 같은 자리를 쓴다. 노는 하나만 굽는다. 글자가 있는 천(TEXT)은 따로 굽는다.
- 색에는 가려진 곳의 어두움(AO)을 옅게 곱한다.
나가는 것(tools/ships/data): <이름>.npz(pos cm·Y위·뱃머리 +Z, nrm, tan, sgn, uv, tri, part = 0 선체 / 1.. 노, oar = 노마다 뿌리·쪽),
<이름>_c.png, <이름>_n.png(녹색 = 위).
"""
import math
import os
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'model'))
import atakebune  # noqa: E402
import panokseon  # noqa: E402
import ship_lib  # noqa: E402

SHIPS = dict(panok=panokseon.panokseon, turtle=panokseon.turtle, atake=atakebune.atakebune, seki=atakebune.sekibune)
TEXT = ('flag', 'nobori', 'sail', 'curtain')
SMOOTH, AO = 32, .55
BAKE = 2048   # 크게 굽고 --size로 줄인다


def split(s):
    """면을 (구울 면, [(본 면, 거울)])로 가른다. 노는 첫 노만 굽고 나머지는 옮겨 쓴다."""
    key = lambda m, pts: (m, tuple(sorted((round(p.x, 3), round(p.y, 3), round(p.z, 3)) for p in pts)))
    side = {}
    main, copies = [], {}
    for i, f in enumerate(s.f):
        if s.group[f[0]] != 'body':
            continue
        side.setdefault(key(s.mat[i], [s.v[k] for k in f]), []).append(i)
    used = set()
    for i, f in enumerate(s.f):
        if s.group[f[0]] != 'body' or i in used:
            continue
        pts = [s.v[k] for k in f]
        name = s.mats[s.mat[i]]
        c = sum(pts, V()) / len(pts)
        if c.x > .004 and not name.startswith(TEXT):
            n = (pts[1] - pts[0]).cross(pts[2] - pts[0])
            for j in side.get(key(s.mat[i], [V((-p.x, p.y, p.z)) for p in pts]), ()):
                q = [s.v[k] for k in s.f[j]]
                m = (q[1] - q[0]).cross(q[2] - q[0])
                if j != i and j not in used and V((-n.x, n.y, n.z)).dot(m) > 0:
                    used.add(j)
                    copies[i] = j
                    break
    main = [i for i, f in enumerate(s.f) if s.group[f[0]] == 'body' and i not in used]
    return main, copies


def make_mesh(name, s, faces):
    me = bpy.data.meshes.new(name)
    vs, fs = [], []
    for i in faces:
        fs.append(list(range(len(vs), len(vs) + len(s.f[i]))))
        vs += [tuple(s.v[k]) for k in s.f[i]]
    me.from_pydata(vs, [], fs)
    for m in s.mats:
        me.materials.append(ship_lib.material(m))
    me.polygons.foreach_set('material_index', [s.mat[i] for i in faces])
    uv = me.uv_layers.new(name='UVMap')
    uv.data.foreach_set('uv', [c for i in faces for t in s.uv[i] for c in t])
    a = me.attributes.new('src', 'INT', 'FACE')
    a.data.foreach_set('value', faces)
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=2e-4)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def smooth(me):
    me.shade_smooth()
    me.set_sharp_from_angle(angle=math.radians(SMOOTH))
    me.update()


def only(ob):
    for o in bpy.context.selected_objects:
        o.select_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob


def bake(ob, kind, img, samples):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = samples
    sc.cycles.use_denoising = False
    for m in ob.data.materials:
        nt = m.node_tree
        b = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
        out = next(n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL')
        tex = [n for n in nt.nodes if n.type == 'TEX_IMAGE' and n.name != 'BAKE']
        uv = nt.nodes.get('UV0') or nt.nodes.new('ShaderNodeUVMap')
        uv.name = 'UV0'
        uv.uv_map = 'UVMap'
        for t in tex:
            nt.links.new(uv.outputs['UV'], t.inputs['Vector'])
        for n in nt.nodes:
            if n.type == 'NORMAL_MAP':
                n.uv_map = 'UVMap'
        em = nt.nodes.get('EM') or nt.nodes.new('ShaderNodeEmission')
        em.name = 'EM'
        col = next(l.from_socket for l in nt.links if l.to_socket == b.inputs['Base Color'])
        nt.links.new(col, em.inputs['Color'])
        nt.links.new((em if kind == 'EMIT' else b).outputs[0], out.inputs['Surface'])
        t = nt.nodes.get('BAKE') or nt.nodes.new('ShaderNodeTexImage')
        t.name = 'BAKE'
        t.image = img
        nt.nodes.active = t
    only(ob)
    bpy.ops.object.bake(type=kind, margin=max(3, 12 * img.size[0] // BAKE), use_clear=True, **({'normal_space': 'TANGENT'} if kind == 'NORMAL' else {}))
    a = np.empty(img.size[0] * img.size[1] * 4, np.float32)
    img.pixels.foreach_get(a)
    return a.reshape(img.size[1], img.size[0], 4)[..., :3]


def shrink(a, size):
    k = a.shape[0] // size
    return a.reshape(size, k, size, k, 3).mean((1, 3))


def save(a, path):
    img = bpy.data.images.new('out', a.shape[1], a.shape[0], alpha=False)
    img.colorspace_settings.name = 'Non-Color'
    img.pixels.foreach_set(np.concatenate([a, np.ones(a.shape[:2] + (1,), np.float32)], -1).astype(np.float32).ravel())
    img.filepath_raw = path
    img.file_format = 'PNG'
    img.save()
    bpy.data.images.remove(img)


def ship(name, size):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = SHIPS[name]()
    main, copies = split(s)
    first = s.oars[0]
    assert first[1] > 0
    ofaces = [i for i, f in enumerate(s.f) if s.group[f[0]] == first[0]]
    base = make_mesh(name + '_base', s, main + ofaces)
    me = base.data
    me.uv_layers.new(name='atlas')
    me.uv_layers.active = me.uv_layers['atlas']
    only(base)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(50), island_margin=.0015, area_weight=0, correct_aspect=True, scale_to_bounds=False)
    bpy.ops.uv.select_all(action='SELECT')
    bpy.ops.uv.average_islands_scale()
    bpy.ops.uv.pack_islands(margin=.0025, rotate=True, shape_method='CONCAVE')
    bpy.ops.object.mode_set(mode='OBJECT')
    smooth(me)
    # 옮겨 쓰는 면: 거울쪽 선체와 나머지 노
    src = np.empty(len(me.polygons), np.int32)
    me.attributes['src'].data.foreach_get('value', src)
    oset = set(ofaces)
    tris = [(tuple(me.vertices[k].co.copy() for k in p.vertices), tuple(me.uv_layers['atlas'].data[l].uv.copy() for l in p.loop_indices), int(src[p.index])) for p in me.polygons]
    P, U, G = [], [], []
    def put(pts, uv, part):
        P.append(pts); U.append(uv); G.append(part)
    ncopy = 0
    for pts, uv, i in tris:
        if i not in oset:
            put(pts, uv, 0)
            if i in copies:
                put(tuple(V((-p.x, p.y, p.z)) for p in reversed(pts)), tuple(reversed(uv)), 0)
                ncopy += 1
        else:
            for k, (_, sd, root) in enumerate(s.oars):
                q = [p - first[2] for p in pts]
                if sd > 0:
                    put(tuple(root + p for p in q), uv, k + 1)
                else:
                    put(tuple(root + V((-p.x, p.y, p.z)) for p in reversed(q)), tuple(reversed(uv)), k + 1)
    full = bpy.data.meshes.new(name + '_full')
    full.from_pydata([tuple(p) for t in P for p in t], [], [(3 * i, 3 * i + 1, 3 * i + 2) for i in range(len(P))])
    lay = full.uv_layers.new(name='atlas')
    lay.data.foreach_set('uv', [c for t in U for q in t for c in q])
    full.attributes.new('part', 'INT', 'FACE').data.foreach_set('value', G)
    bm = bmesh.new()
    bm.from_mesh(full)
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=2e-4)
    bm.to_mesh(full)
    bm.free()
    smooth(full)
    fo = bpy.data.objects.new(name + '_full', full)
    bpy.context.scene.collection.objects.link(fo)
    # 가리는 것: 굽는 면과 겹치지 않는 복사본만
    occ = bpy.data.meshes.new(name + '_occ')
    keep = []
    for pts, uv, i in tris:
        if i in copies:
            keep.append(tuple(V((-p.x, p.y, p.z)) for p in reversed(pts)))
    occ.from_pydata([tuple(p) for t in keep for p in t], [], [(3 * i, 3 * i + 1, 3 * i + 2) for i in range(len(keep))])
    oo = bpy.data.objects.new(name + '_occ', occ)
    bpy.context.scene.collection.objects.link(oo)
    fo.hide_render = True
    world = bpy.data.worlds.new('w')
    bpy.context.scene.world = world
    world.light_settings.distance = 1.2
    def image(kind, side=BAKE):
        im = bpy.data.images.new(kind, side, side, float_buffer=True, alpha=False)
        im.colorspace_settings.name = 'Non-Color'
        return im
    lin = bake(base, 'EMIT', image('c'), 1)
    col = np.where(lin <= .0031308, lin * 12.92, 1.055 * np.maximum(lin, 1e-6) ** (1 / 2.4) - .055)
    nrm = bake(base, 'NORMAL', image('n'), 1)
    ao = bake(base, 'AO', image('a', BAKE // 4), 32)   # 부드러운 값이라 작게 굽고 늘린다
    ao = ao.repeat(4, 0).repeat(4, 1)
    col = col * (1 - AO + AO * np.clip(ao, 0, 1))
    n = shrink(nrm, size) * 2 - 1
    n /= np.maximum(np.linalg.norm(n, axis=-1, keepdims=True), 1e-6)
    out = os.path.join(HERE, 'data', name)
    save(np.clip(shrink(col, size), 0, 1), out + '_c.png')
    save(n * .5 + .5, out + '_n.png')
    # 꼭짓점: 고리마다 (자리, 법선, 접선, UV)를 모아 같은 것을 합친다
    full.calc_tangents(uvmap='atlas')
    nl = len(full.loops)
    vi = np.empty(nl, np.int32); full.loops.foreach_get('vertex_index', vi)
    co = np.empty(len(full.vertices) * 3, np.float32); full.vertices.foreach_get('co', co)
    no = np.empty(nl * 3, np.float32); full.loops.foreach_get('normal', no)
    ta = np.empty(nl * 3, np.float32); full.loops.foreach_get('tangent', ta)
    sg = np.empty(nl, np.float32); full.loops.foreach_get('bitangent_sign', sg)
    uv = np.empty(nl * 2, np.float32); full.uv_layers['atlas'].data.foreach_get('uv', uv)
    part = np.empty(len(full.polygons), np.int32); full.attributes['part'].data.foreach_get('value', part)
    co, no, ta, uv = co.reshape(-1, 3)[vi], no.reshape(-1, 3), ta.reshape(-1, 3), uv.reshape(-1, 2)
    yup = lambda a: np.stack([a[:, 0], a[:, 2], -a[:, 1]], 1)
    row = np.concatenate([yup(co) * 100, yup(no), yup(ta), sg[:, None], uv[:, :1], 1 - uv[:, 1:], np.repeat(part, 3)[:, None]], 1).astype(np.float32)
    uniq, inv = np.unique(np.round(row, 4), axis=0, return_inverse=True)
    roots = np.array([(r.x * 100, r.z * 100, -r.y * 100, sd) for _, sd, r in s.oars], np.float32)
    np.savez_compressed(out + '.npz', pos=uniq[:, :3], nrm=uniq[:, 3:6], tan=uniq[:, 6:9], sgn=uniq[:, 9], uv=uniq[:, 10:12], part=uniq[:, 12].astype(np.int16),
                        tri=inv.reshape(-1, 3).astype(np.uint16), oar=roots)
    a2 = sum(abs((t[1] - t[0]).cross(t[2] - t[0])) / 2 for _, t, _ in tris)
    print('BAKED', name, 'tri', len(full.polygons), 'vert', len(uniq), 'mirrored', ncopy, 'oars', len(s.oars), 'atlas fill %.2f' % a2, 'tri in model', sum(len(f) - 2 for f in s.f))


args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
size = int(args[args.index('--size') + 1]) if '--size' in args else 1024
for nm in [a for a in args if a in SHIPS] or list(SHIPS):
    ship(nm, size)
