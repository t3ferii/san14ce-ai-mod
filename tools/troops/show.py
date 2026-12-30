"""깎은 모형을 블렌더에서 읽어 그린다: blender -b --factory-startup --python show.py -- <npz> <나갈 png> [방향 x,y,z ...]"""
import math
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector as V


def load(path, loc=(0, 0, 0), name=None):
    d = np.load(path)
    name = name or path.replace('\\', '/').split('/')[-1][:-4]
    me = bpy.data.meshes.new(name)
    # 같은 자리의 점은 묶어 매끈하게(무늬는 모서리마다 따로)
    key = np.round(d['pos'], 4)
    uq, inv = np.unique(np.concatenate([key, d['bone'][:, None]], 1), axis=0, return_inverse=True)
    inv = inv.reshape(-1)
    tri = [t for t in d['tri']]
    good = [i for i, t in enumerate(tri) if len(set(inv[t])) == 3]
    me.from_pydata(uq[:, :3].tolist(), [], [inv[tri[i]].tolist() for i in good])
    uv = me.uv_layers.new(name='UV')
    lay = np.array([d['uv'][v] for i in good for v in tri[i]], 'f4')
    uv.data.foreach_set('uv', lay.ravel())
    me.polygons.foreach_set('use_smooth', [bool(d['smooth'][i]) for i in good])
    m = bpy.data.materials.new(name); m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'); t = m.node_tree.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(path[:-4] + '.png')
    m.node_tree.links.new(t.outputs[0], b.inputs['Base Color']); b.inputs['Roughness'].default_value = .75
    me.materials.append(m)
    me.set_sharp_from_angle(angle=math.radians(52))
    ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob)
    arm = bpy.data.armatures.new(name + '_뼈'); rig = bpy.data.objects.new(name + '_뼈', arm); bpy.context.scene.collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig; bpy.ops.object.mode_set(mode='EDIT')
    for n, p in zip(d['names'], d['pivot']):
        e = arm.edit_bones.new(str(n)); e.head = V(p.tolist()); e.tail = e.head + V((0, .3, 0))
    for n, p in zip(d['names'], d['parent']):
        if p >= 0: arm.edit_bones[str(n)].parent = arm.edit_bones[str(d['names'][p])]
    bpy.ops.object.mode_set(mode='OBJECT')
    for i, n in enumerate(d['names']): ob.vertex_groups.new(name=str(n)).add(np.where(uq[:, 3] == i)[0].tolist(), 1, 'REPLACE')
    mod = ob.modifiers.new('뼈', 'ARMATURE'); mod.object = rig; ob.parent = rig; rig.location = loc
    return rig, ob


def stage(w, h, scale, bg=(.27, .31, .2)):
    s = bpy.context.scene
    W = bpy.data.worlds.new('w'); s.world = W; W.use_nodes = True
    next(n for n in W.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.62, .64, .68, 1)
    sun = bpy.data.objects.new('해', bpy.data.lights.new('해', 'SUN')); sun.data.energy = 2.6; sun.rotation_euler = (.75, -.35, -.5); s.collection.objects.link(sun)
    me = bpy.data.meshes.new('땅'); me.from_pydata([(-90, -90, 0), (90, -90, 0), (90, 90, 0), (-90, 90, 0)], [], [(0, 1, 2, 3)]); g = bpy.data.materials.new('땅'); g.use_nodes = True
    n = next(k for k in g.node_tree.nodes if k.type == 'BSDF_PRINCIPLED'); n.inputs['Base Color'].default_value = (*bg, 1); n.inputs['Roughness'].default_value = 1; me.materials.append(g); s.collection.objects.link(bpy.data.objects.new('땅', me))
    cam = bpy.data.objects.new('눈', bpy.data.cameras.new('눈')); s.collection.objects.link(cam); s.camera = cam; cam.data.type = 'ORTHO'; cam.data.ortho_scale = scale; cam.data.clip_end = 500
    s.view_settings.view_transform = 'Standard'; s.render.resolution_x, s.render.resolution_y = w, h
    return cam


def shoot(cam, d, at, out):
    d = V(d).normalized(); cam.location = V(at) + d * 60; cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.render.filepath = out; bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    a = sys.argv[sys.argv.index('--') + 1:]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    # 한 장에 네 방향: 모형을 돌려 나란히 놓는다
    for i, ang in enumerate((0, -62, -118, 180)):
        rig, _ = load(a[0], (i * 5.6, 0, 0)); rig.rotation_euler = (0, 0, math.radians(ang))
    cam = stage(2000, 900, 23); bpy.context.scene.eevee.taa_render_samples = 24
    shoot(cam, (0, -1, .55), (8.4, 0, 2.9), a[1])
