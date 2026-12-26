import bpy, sys, math, mathutils
a = sys.argv[sys.argv.index('--') + 1:]; bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; S.render.engine = 'BLENDER_WORKBENCH'; S.render.resolution_x, S.render.resolution_y = 1900, 1250
bpy.ops.wm.obj_import(filepath=a[0], forward_axis='NEGATIVE_Z', up_axis='Y')
col = {'white': (.93,.93,.92), 'glass': (.10,.14,.18), 'blueGlass': (.18,.36,.50), 'pane': (.2,.25,.3), 'metal': (.35,.36,.38), 'zinc': (.55,.57,.60), 'copper': (.62,.34,.20), 'govStone': (.80,.72,.57), 'sandstone': (.82,.70,.50), 'lime': (.82,.74,.58), 'limeDet': (.92,.88,.80), 'plaster': (.88,.80,.58), 'concrete': (.66,.65,.62), 'roof': (.48,.47,.46), 'brickRed': (.45,.17,.13), 'carpet': (.55,.2,.2), 'aquaticGlass': (.2,.4,.45), 'gold': (.75,.6,.25), 'railing': (.1,.1,.1), 'mansard': (.3,.5,.5)}
for m in bpy.data.materials: m.diffuse_color = (*col.get(m.name.split('.')[0], (1, 0, 1)), 1)
sh = S.display.shading; sh.light = 'STUDIO'; sh.color_type = 'MATERIAL'; sh.show_shadows = True; sh.show_cavity = True; S.display.light_direction = (.5, .6, .65); sh.shadow_intensity = .4
w = bpy.data.worlds.new('w'); S.world = w; w.color = (.62, .75, .92); S.view_settings.view_transform = 'Standard'
b = [o.matrix_world @ mathutils.Vector(c) for o in S.objects for c in o.bound_box]; lo = [min(v[i] for v in b) for i in range(3)]; hi = [max(v[i] for v in b) for i in range(3)]; c = mathutils.Vector([(lo[i] + hi[i]) / 2 for i in range(3)])
cam = bpy.data.cameras.new('c'); cam.clip_end = 5000; cam.type = 'ORTHO'; co = bpy.data.objects.new('c', cam); S.collection.objects.link(co); S.camera = co; cam.ortho_scale = max(hi[0] - lo[0], (hi[1] - lo[1]) * .95) * 1.08
AZ = [float(v) for v in a[2].split(',')] if len(a) > 2 else [35, 215]
TILT = float(a[3]) if len(a) > 3 else .62
for k, (az, n) in enumerate([(v, '_%d' % (i + 1)) for i, v in enumerate(AZ)]):
    d = mathutils.Vector((math.sin(math.radians(az)) * .8, -math.cos(math.radians(az)) * .8, TILT)); co.location = c + d * 1500; co.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); S.render.filepath = a[1] + n + '.png'; bpy.ops.render.render(write_still=True)
