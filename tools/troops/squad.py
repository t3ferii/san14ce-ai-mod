"""한 부대 = 셋(병기는 하나). 지도 칸 위에서 원작 창병 부대와 나란히 그린다.
blender -b --factory-startup --python squad.py -- <npz> <부대> <나갈 폴더> <첫 장> <끝 장> [원작 병사 npz(점 p, 면 t). 저장소에 넣지 않는다]"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import numpy as np
import motion
import play
import show
from lay import LAY, SLOT

HEX = 4.68
path, unit, out, f0, f1 = sys.argv[sys.argv.index('--') + 1:][:5]
orig = sys.argv[-1] if sys.argv[-1].endswith('.npz') and sys.argv[-1] != path else None
bpy.ops.wm.read_factory_settings(use_empty=True)
col = bpy.context.scene.collection
m = bpy.data.materials.new('줄'); m.use_nodes = True; next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED').inputs['Base Color'].default_value = (.5, .5, .42, 1)
c = [(HEX * math.cos(k * math.pi / 3), HEX * math.sin(k * math.pi / 3)) for k in range(6)]
me = bpy.data.meshes.new('칸'); me.from_pydata([(x * q, y * q, .02) for q in (.97, 1) for x, y in c], [], [(k, (k + 1) % 6, (k + 1) % 6 + 6, k + 6) for k in range(6)]); me.materials.append(m)
for i in range(-3, 6):
    for j in range(-3, 4):
        o = bpy.data.objects.new('칸', me); o.location = (i * HEX * 1.5, j * HEX * math.sqrt(3) + (i % 2) * HEX * math.sqrt(3) / 2, 0); col.objects.link(o)
if orig:
    d = np.load(orig); s = bpy.data.meshes.new('원작'); s.from_pydata(d['p'].tolist(), [], d['t'].tolist())
    g = bpy.data.materials.new('원작'); g.use_nodes = True; next(n for n in g.node_tree.nodes if n.type == 'BSDF_PRINCIPLED').inputs['Base Color'].default_value = (.10, .13, .17, 1); s.materials.append(g)
    for y in (-1.8, 0, 1.8):
        for x in (-4.5, -2.25, 0, 2.25, 4.5):
            o = bpy.data.objects.new('원작', s); o.location = (x * .8, y, 0); col.objects.link(o)
X = HEX * 3
P = motion.Player(unit, path); size, SLOT = LAY.get(unit, (1, SLOT)); rigs = [show.load(path, (X + x, y, 0))[0] for x, y in SLOT]
for rig in rigs: rig.scale = (size,) * 3
cam = show.stage(1200, 700, 27); bpy.context.scene.eevee.taa_render_samples = 12
for f in range(int(f0), int(f1)):
    for i, rig in enumerate(rigs):                                  # 셋이 조금씩 때를 달리한다. 달리기 두 번 다음에 공격
        s = (f * 3 - i * 9) % 176
        k, t = (1, s % 38 / 38) if s < 76 else (2, (s - 76) / 100)
        play.pose(rig, P(k, t)[0])
    bpy.context.view_layer.update()
    show.shoot(cam, (-.55, -1, .8), (X / 2, 0, 1.6), f'{out}/{f:03d}.png')
