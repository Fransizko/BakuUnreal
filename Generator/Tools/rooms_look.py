import bpy, sys, math, mathutils
a = sys.argv[sys.argv.index('--') + 1:]; bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; S.render.engine = 'BLENDER_WORKBENCH'; S.render.resolution_x, S.render.resolution_y = 1900, 760
bpy.ops.wm.obj_import(filepath=a[0], forward_axis='NEGATIVE_Z', up_axis='Y')
for m in bpy.data.materials:
    h = m.name.split('.')[0][1:]
    if len(h) == 6: m.diffuse_color = (*[(int(h[i:i + 2], 16) / 255) ** 2.2 for i in (0, 2, 4)], 1)
sh = S.display.shading; sh.light = 'STUDIO'; sh.color_type = 'MATERIAL'; sh.show_cavity = True; sh.cavity_type = 'BOTH'; sh.show_backface_culling = False
b = [o.matrix_world @ mathutils.Vector(c) for o in S.objects if o.type == 'MESH' for c in o.bound_box]; x0, x1 = min(v.x for v in b), max(v.x for v in b); y0, y1 = min(v.y for v in b), max(v.y for v in b)
c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.ortho_scale = (x1 - x0) * 1.04; c.clip_start = float(a[2]) if len(a) > 2 else 26.2; co = bpy.data.objects.new('c', c); S.collection.objects.link(co); S.camera = co
d = mathutils.Vector((0, .62, .78)); t = mathutils.Vector(((x0 + x1) / 2, (y0 + y1) / 2, 1)); co.location = t + d * 30; co.rotation_euler = (t - co.location).to_track_quat('-Z', 'Y').to_euler(); S.render.filepath = a[1]; bpy.ops.render.render(write_still=True); print('ROOMS', x0, x1, y0, y1)
