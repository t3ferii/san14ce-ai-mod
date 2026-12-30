"""네 동작을 함께 움직여 그린다(두 줄 두 칸): blender -b --factory-startup --python play.py -- <npz> <부대> <나갈 폴더> <첫 장> <끝 장>  (1초 20장). 첫 장이 '3,9,13'이면 그 장들만"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import motion
import show


def pose(rig, p):
    for pb in rig.pose.bones:
        pb.rotation_mode = 'XYZ'
        v = p[pb.name]
        pb.rotation_euler = [math.radians(x) for x in v[:3]]; pb.location = v[3:]


if __name__ == '__main__':
    path, unit, out, f0, f1 = sys.argv[sys.argv.index('--') + 1:]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    P, rigs = motion.Player(unit, path), []
    for m in range(4):
        rig, _ = show.load(path, (m % 2 * 10.5, -(m // 2) * 11.5, 0)); rig.rotation_euler = (0, 0, math.radians(-58)); rigs.append(rig)
    cam = show.stage(1200, 960, 21)
    bpy.context.scene.eevee.taa_render_samples = 12
    for f in map(int, f0.split(',')) if ',' in f0 else range(int(f0), int(f1)):
        s = f * 3                                                   # 60분의 1초
        for m, rig in enumerate(rigs):
            n = motion.FRAMES[m]
            t = min(s % 132 / n, 1) if m == 3 else (s % n) / n
            pose(rig, P(m, t)[0])
        bpy.context.view_layer.update()
        show.shoot(cam, (0, -1, .62), (5.2, -5.75, 2.6), f'{out}/{f:03d}.png')
