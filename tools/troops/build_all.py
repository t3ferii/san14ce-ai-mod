"""네 부대를 만들어 .blend와 GLB로 내보낸다(블렌더에서 돌린다).
  blender.exe -b --factory-startup -t 4 --python-exit-code 1 --python tools/troops/build_all.py"""
import os, sys
import bpy
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'model'))
bpy.ops.wm.read_factory_settings(use_empty=True)
import troops
root = os.environ['SHIP_ROOT']; bpy.context.scene.frame_end = 48
for i, (k, f) in enumerate(troops.ALL.items()):
    rig = f().build((i * 5.6, 0, 0)); rig.hide_set(False)
    for o in bpy.data.objects: o.select_set(o == rig or o.parent == rig)
    rig.location.x = 0; bpy.context.view_layer.update(); bpy.ops.export_scene.gltf(filepath=os.path.join(root, '모델', f'{rig.name}.glb'), use_selection=True, export_format='GLB'); rig.location.x = i * 5.6; rig.hide_set(True)
bpy.data.objects.new('해', bpy.data.lights.new('해', 'SUN')); sun = bpy.data.objects['해']; sun.data.energy = 3.5; sun.rotation_euler = (.75, -.35, -.5); bpy.context.scene.collection.objects.link(sun)
bpy.ops.file.make_paths_absolute(); bpy.ops.wm.save_as_mainfile(filepath=os.path.join(root, '육지부대.blend')); print('BUILT', sorted(os.listdir(os.path.join(root, '모델'))))
