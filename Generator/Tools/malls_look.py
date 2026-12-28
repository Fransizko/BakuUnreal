# Pictures of malls_try.js: -- file.obj out "x,h,z,tx,th,tz[,lens]" ...
import bpy, sys, json, math
from mathutils import Vector
a = sys.argv[sys.argv.index('--') + 1:]; bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene
bpy.ops.wm.obj_import(filepath=a[0], forward_axis='NEGATIVE_Z', up_axis='Y'); pal = json.load(open(a[0] + '.json'))
col = {'white': (.9, .9, .89), 'blueGlass': (.10, .20, .26), 'pane': (.10, .13, .16), 'concrete': (.62, .61, .58), 'flagStone': (.80, .78, .72), 'hedge': (.2, .33, .12), 'roof': (.4, .39, .37), 'kerb': (.6, .6, .58), 'railing': (.5, .55, .6)}
lin = lambda v: v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4
for m in bpy.data.materials:
    n = m.name.split('.')[0]; k = n.rsplit('_', 1); c = col.get(n) or (tuple(int(pal[int(k[1])][i:i + 2], 16) / 255 for i in (1, 3, 5)) if len(k) > 1 and k[1].isdigit() and int(k[1]) < len(pal) else col.get(k[0], (1, 0, 1)))
    m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF'] if 'Principled BSDF' in m.node_tree.nodes else m.node_tree.nodes.new('ShaderNodeBsdfPrincipled'); b.inputs['Base Color'].default_value = (*[lin(v) for v in c], 1); b.inputs['Roughness'].default_value = .08 if 'lass' in n or 'pane' in n else .6
    if 'lass' in n: b.inputs['Metallic'].default_value = .4
w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.5, .67, .95, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .8
l = bpy.data.lights.new('sun', 'SUN'); l.energy = 3.4; l.angle = .01; o = bpy.data.objects.new('sun', l); o.rotation_euler = (math.radians(50), 0, math.radians(-35)); S.collection.objects.link(o)
bpy.ops.mesh.primitive_plane_add(size=6000, location=(0, 0, -.4)); g = bpy.data.materials.new('g'); g.use_nodes = True; g.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.12, .15, .17, 1); bpy.context.object.data.materials.append(g)
S.render.engine = [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items if 'EEVEE' in e.identifier][0]; S.eevee.taa_render_samples = 12; S.render.resolution_x, S.render.resolution_y = 1400, 800; S.view_settings.view_transform = 'AgX'
B = lambda x, h, z: Vector((x, z, h))
for i, v in enumerate(a[2:]):
    q = [float(k) for k in v.split(',')]; c = bpy.data.cameras.new('c'); c.lens = q[6] if len(q) > 6 else 28; c.clip_end = 5000; c.clip_start = .3; o = bpy.data.objects.new('c', c); S.collection.objects.link(o); o.location = B(*q[:3]); o.rotation_euler = (B(*q[3:6]) - o.location).to_track_quat('-Z', 'Y').to_euler(); S.camera = o; S.render.filepath = a[1] + '_%d.png' % (i + 1); bpy.ops.render.render(write_still=True)
