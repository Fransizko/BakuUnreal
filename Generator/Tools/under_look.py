# Pictures of under_try.js with the real surfaces and the worked-out light: blender -b --factory-startup -P under_look.py -- file.obj out   (cameras: file.obj.cam)
import bpy, sys, math, os
from mathutils import Vector
a = sys.argv[sys.argv.index('--') + 1:]; bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; TEX = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Assets', 'Baku', 'Resources', 'Textures')
bpy.ops.wm.obj_import(filepath=a[0], forward_axis='NEGATIVE_Z', up_axis='Y'); col = {'uIron': (.02, .02, .022), 'uMirror': (.30, .27, .24), 'uLamp': (1, .96, .9), 'uPoly': (.02, .22, .16), 'uGlass': (.6, .75, .72), 'ground': (.42, .4, .37)}; LIKE = {'uSlateD': ('uSlate', .42), 'uGranite': ('uGrey', .42), 'uRose': ('uPanel', .85)}
for m in bpy.data.materials:
    n = m.name.split('.')[0]; f, k = LIKE.get(n, (n, 1)); f = os.path.join(TEX, f + '.png'); m.use_nodes = True; t = m.node_tree; b = t.nodes.get('Principled BSDF') or t.nodes.new('ShaderNodeBsdfPrincipled'); c = t.nodes.new('ShaderNodeRGB'); c.outputs[0].default_value = (*col.get(n, (1, 0, 1)), 1); src = c.outputs[0]
    if n not in col and os.path.exists(f):
        i = t.nodes.new('ShaderNodeTexImage'); i.image = bpy.data.images.load(f, check_existing=True); i.image.alpha_mode = 'CHANNEL_PACKED'; q = t.nodes.new('ShaderNodeVectorMath'); q.operation = 'SCALE'; q.inputs['Scale'].default_value = k; t.links.new(i.outputs[0], q.inputs[0]); src = q.outputs[0]; r = t.nodes.new('ShaderNodeMath'); r.operation = 'SUBTRACT'; r.inputs[0].default_value = 1.04; t.links.new(i.outputs[1], r.inputs[1]); t.links.new(r.outputs[0], b.inputs['Roughness'])
    if n in ('uGlass', 'uPoly'): b.inputs['Alpha'].default_value = .2 if n == 'uGlass' else .6; m.surface_render_method = 'BLENDED'
    t.links.new(src, b.inputs['Base Color']); b.inputs['Metallic'].default_value = {'uSteel': .8, 'uMirror': .9}.get(n, 0)
    if n == 'uMirror': b.inputs['Roughness'].default_value = .12
    if n == 'ground': continue
    v = t.nodes.new('ShaderNodeVertexColor'); v.layer_name = bpy.data.meshes[0].color_attributes[0].name; s = t.nodes.new('ShaderNodeSeparateColor'); t.links.new(v.outputs[0], s.inputs[0]); w = t.nodes.new('ShaderNodeMath'); w.operation = 'MULTIPLY_ADD'; t.links.new(s.outputs[1], w.inputs[0]); w.inputs[1].default_value = .12; t.links.new(s.outputs[0], w.inputs[2]); t.links.new(src, b.inputs['Emission Color']); e = t.nodes.new('ShaderNodeMath'); e.operation = 'MULTIPLY'; e.inputs[1].default_value = 6 if n == 'uLamp' else .8; t.links.new(w.outputs[0], e.inputs[0]); t.links.new(e.outputs[0], b.inputs['Emission Strength'])
w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.35, .55, .9, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .5
l = bpy.data.lights.new('sun', 'SUN'); l.energy = 3; o = bpy.data.objects.new('sun', l); o.rotation_euler = (math.radians(42), 0, math.radians(-38)); S.collection.objects.link(o)
S.render.engine = [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items if 'EEVEE' in e.identifier][0]; S.eevee.taa_render_samples = 8; S.render.resolution_x, S.render.resolution_y = 1280, 720; S.view_settings.view_transform = 'AgX'; S.view_settings.look = 'AgX - Medium High Contrast'
try: S.eevee.use_raytracing = True
except Exception: pass
B = lambda x, h, z: Vector((x, z, h))
for i, v in enumerate(open(a[0] + '.cam').read().split('\n')):
    q = [float(k) for k in v.split(',')]; c = bpy.data.cameras.new('c'); c.lens = 20; c.clip_end = 3000; c.clip_start = .05; o = bpy.data.objects.new('c', c); S.collection.objects.link(o); o.location = B(*q[:3]); o.rotation_euler = (B(*q[3:6]) - o.location).to_track_quat('-Z', 'Y').to_euler(); S.camera = o; S.render.filepath = a[1] + '_%d.png' % (i + 1); bpy.ops.render.render(write_still=True)
