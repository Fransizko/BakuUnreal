# Pictures of malls_try.js with the real surfaces: blender -b --factory-startup -P malls_look.py -- file.obj out "x,h,z,tx,th,tz[,lens]" ...   Set NIGHT=1 for the evening.
import bpy, sys, json, math, os
from mathutils import Vector
a = sys.argv[sys.argv.index('--') + 1:]; bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; NIGHT = os.environ.get('NIGHT')
bpy.ops.wm.obj_import(filepath=a[0], forward_axis='NEGATIVE_Z', up_axis='Y'); pal = json.load(open(a[0] + '.json')); TEX = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Assets', 'Baku', 'Resources', 'Textures')
col = {'limeDet': (.8, .74, .62), 'woodPanel': (.42, .28, .17), 'white': (.9, .9, .89), 'blueGlass': (.10, .20, .26), 'pane': (.10, .13, .16), 'concrete': (.62, .61, .58), 'hedge': (.2, .33, .12), 'roof': (.4, .39, .37), 'railing': (.5, .55, .6), 'shopGlass': (.3, .26, .2), 'pool': (.1, .4, .42), 'gold': (.85, .66, .25), 'marking': (.9, .9, .9), 'uIron': (.05, .05, .055), 'uSteel': (.6, .61, .62), 'uGlass': (.6, .72, .7), 'zinc': (.55, .57, .6), 'uGranite': (.3, .3, .3), 'uSignBlue': (.1, .35, .55), 'white': (.9, .9, .88), 'yellow': (.8, .65, .2), 'ulubeyGrass': (.25, .42, .16)}
METAL = {'skinBlue': .9, 'skinClear': .7, 'skinDark': .8, 'sash': .5, 'sheetSteel': .4, 'sheetBlack': .3, 'slats': .5, 'sheetWhite': .1}; lin = lambda v: v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4
for m in bpy.data.materials:
    n = m.name.split('.')[0]; k = n.rsplit('_', 1); base = k[0] if len(k) > 1 and k[1].isdigit() else n; f = os.path.join(TEX, base + '.png'); m.use_nodes = True; t = m.node_tree; b = t.nodes.get('Principled BSDF') or t.nodes.new('ShaderNodeBsdfPrincipled')
    c = tuple(int(pal[int(k[1])][i:i + 2], 16) / 255 for i in (1, 3, 5)) if base in ('shopPaint', 'shopGlow') and k[1].isdigit() and int(k[1]) < len(pal) else col.get(base, (1, 0, 1))
    if os.path.exists(f) and base not in ('railing',):
        i = t.nodes.new('ShaderNodeTexImage'); i.image = bpy.data.images.load(f, check_existing=True); i.image.alpha_mode = 'CHANNEL_PACKED'; t.links.new(i.outputs[0], b.inputs['Base Color']); r = t.nodes.new('ShaderNodeMath'); r.operation = 'SUBTRACT'; r.inputs[0].default_value = 1; t.links.new(i.outputs[1], r.inputs[1])
        if base not in ('mural', 'posters', 'hedge', 'flagStone'): t.links.new(r.outputs[0], b.inputs['Roughness'])
        if base == 'mural': b.inputs['Emission Strength'].default_value = .5; t.links.new(i.outputs[0], b.inputs['Emission Color'])
        g = f[:-4] + '_n.png'
        if os.path.exists(g): j = t.nodes.new('ShaderNodeTexImage'); j.image = bpy.data.images.load(g, check_existing=True); j.image.colorspace_settings.name = 'Non-Color'; q = t.nodes.new('ShaderNodeNormalMap'); t.links.new(j.outputs[0], q.inputs['Color']); t.links.new(q.outputs[0], b.inputs['Normal'])
    else: b.inputs['Base Color'].default_value = (*[lin(v) for v in c], 1); b.inputs['Roughness'].default_value = .1 if 'lass' in n or base == 'pool' else .5
    if base == 'shopGlow': b.inputs['Emission Color'].default_value = (*[lin(v) for v in c], 1); b.inputs['Emission Strength'].default_value = 5 if NIGHT else .9
    if NIGHT and base in ('shopGlass', 'skinClear'): b.inputs['Emission Color'].default_value = (1, .7, .4, 1); b.inputs['Emission Strength'].default_value = .5
    b.inputs['Metallic'].default_value = METAL.get(base, 0)
if os.environ.get('CULL'):  # walls turned the wrong way are not seen in the game
    for m in bpy.data.materials: m.use_backface_culling = True
w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; bg = w.node_tree.nodes['Background']
if NIGHT: bg.inputs[0].default_value = (.03, .05, .11, 1); bg.inputs[1].default_value = .6
else:
    s = w.node_tree.nodes.new('ShaderNodeTexGradient'); s.gradient_type = 'LINEAR'; tc = w.node_tree.nodes.new('ShaderNodeTexCoord'); mp = w.node_tree.nodes.new('ShaderNodeSeparateXYZ'); cr = w.node_tree.nodes.new('ShaderNodeValToRGB'); L = w.node_tree.links; L.new(tc.outputs['Generated'], mp.inputs[0]); L.new(mp.outputs[2], cr.inputs[0]); L.new(cr.outputs[0], bg.inputs[0]); e = cr.color_ramp.elements; e[0].color = (.72, .82, .95, 1); e[0].position = .02; e[1].color = (.10, .24, .62, 1); e[1].position = .8; q = cr.color_ramp.elements.new(0); q.color = (.2, .2, .2, 1); bg.inputs[1].default_value = .75
l = bpy.data.lights.new('sun', 'SUN'); l.energy = .15 if NIGHT else 3.6; l.color = (1, .93, .82); l.angle = .01; o = bpy.data.objects.new('sun', l); o.rotation_euler = (math.radians(48), 0, math.radians(-38)); S.collection.objects.link(o)
bpy.ops.mesh.primitive_plane_add(size=6000, location=(0, 0, -.12)); g = bpy.data.materials.new('g'); g.use_nodes = True; g.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.08, .08, .085, 1); bpy.context.object.data.materials.append(g)
S.render.engine = [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items if 'EEVEE' in e.identifier][0]; S.eevee.taa_render_samples = 16; S.render.resolution_x, S.render.resolution_y = 1500, 900; S.view_settings.view_transform = 'AgX'; S.view_settings.look = 'AgX - Medium High Contrast'
try: S.eevee.use_raytracing = True
except Exception: pass
B = lambda x, h, z: Vector((x, z, h))
for i, v in enumerate(a[2:]):
    q = [float(k) for k in v.split(',')]; c = bpy.data.cameras.new('c'); c.lens = q[6] if len(q) > 6 else 28; c.clip_end = 5000; c.clip_start = .3; o = bpy.data.objects.new('c', c); S.collection.objects.link(o); o.location = B(*q[:3]); o.rotation_euler = (B(*q[3:6]) - o.location).to_track_quat('-Z', 'Y').to_euler(); S.camera = o; S.render.filepath = a[1] + '_%d.png' % (i + 1); bpy.ops.render.render(write_still=True)
