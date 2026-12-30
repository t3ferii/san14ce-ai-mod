"""모든 부대를 한 장에(앞의 16종, 끝에 samguk을 붙이면 삼국 지역 13종): blender -b --factory-startup --python gallery.py -- <모델 폴더> <나갈 폴더> <첫 장> <끝 장> [still]"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import motion
import play
import show

ROWS = (('gogu', 'baek', 'silla', 'baekma'), ('hopyo', 'nan', 'geomcha', 'mongol'), ('paengbae', 'seungbyeong', 'uibyeong', 'hwacha'), ('wangu', 'jochong', 'horo', 'jeolgang'))
SAM = (('daegeuk', 'hamjin', 'baegi', 'mudang'), ('haebeon', 'deunggap', 'hwanggeon', 'gangjok'), ('maengsu', 'ohwan', 'mogu'), ('wonyung', 'byeokryeok'))
if 'samguk' in sys.argv: sys.argv.remove('samguk'); ROWS = SAM
src, out, f0, f1 = sys.argv[sys.argv.index('--') + 1:][:4]; still = sys.argv[-1] == 'still'
bpy.ops.wm.read_factory_settings(use_empty=True); U = []
for r, row in enumerate(ROWS):
    for c, u in enumerate(row):
        p = f'{src}/{u}.npz'; rig, _ = show.load(p, (c * 8.6, -r * 9.6, 0)); rig.rotation_euler = (0, 0, math.radians(-52)); U.append((u, rig, motion.Player(u, p)))
cam = show.stage(*((2400, 2300) if still else (1000, 960)), 37); bpy.context.scene.eevee.taa_render_samples = 24 if still else 10
for f in range(int(f0), int(f1)):
    s = f * 3 % 261; m, t = (1, s % 38 / 38) if s < 76 else (2, (s - 76) / 100) if s < 176 else (3, (s - 176) / 85)
    if still: m, t = 0, 0
    for u, rig, P in U: play.pose(rig, P(m, t)[0])
    bpy.context.view_layer.update(); show.shoot(cam, (0, -1, .72), (12.9, -14.4, 2.2), f'{out}/{f:03d}.png')
