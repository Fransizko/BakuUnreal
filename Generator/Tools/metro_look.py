# Pictures of the station halls without Unreal: blender -b -P metro_look.py -- 0 1 2 ...  -> Shots/bax/hall_<n>.png
import bpy, sys, os, json, re, math, mathutils
BAKU = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace('\\', '/')   # project folder
R = [m.groups() for m in re.finditer(r'\{ TEXT\("([^"]+)"\), (\d), 0x(\w+), 0x(\w+), 0x(\w+), 0x(\w+) \}', open(BAKU + '/Baku/Source/Baku/BakuMetro.cpp', encoding='utf8').read())]
def rgb(h): return [((int(h[i:i + 2], 16) / 255) ** 2.2) for i in (0, 2, 4)]
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; S.render.engine = 'BLENDER_WORKBENCH'; S.render.resolution_x, S.render.resolution_y = 720, 420; sh = S.display.shading; sh.light = 'STUDIO'; sh.color_type = 'MATERIAL'; sh.show_cavity = True; sh.cavity_type = 'BOTH'; sh.show_backface_culling = True
c = bpy.data.cameras.new('c'); c.lens = 20; co = bpy.data.objects.new('c', c); S.collection.objects.link(co); S.camera = co
for i in [int(a) for a in sys.argv[sys.argv.index('--') + 1:]]:
    for o in list(S.objects):
        if o.type == 'MESH': bpy.data.objects.remove(o)
    g = json.load(open(BAKU + '/Export/Metro/Hall_s%d.gltf' % i)); g['nodes'] = [{'mesh': 0}]; g['scenes'] = [{'nodes': [0]}]; g['scene'] = 0; q = BAKU + '/Export/Metro/_look%d.gltf' % i; json.dump(g, open(q, 'w')); bpy.ops.import_scene.gltf(filepath=q); os.remove(q); r = R[i]
    for o in [o for o in S.objects if o.type == 'MESH']:
        me = o.data; at = me.color_attributes[0]; idx = {}
        for p in me.polygons:   # one material per colour, so that the simple renderer can show it
            n = me.materials[p.material_index].name.split('.')[0][2:] if p.material_index not in idx else None
            if n is not None: idx[p.material_index] = n
        base = {k: n for k, n in idx.items()}; made = {}
        for p in me.polygons:
            n = base[p.material_index]
            col = {'wall': rgb(r[2]), 'column': rgb(r[3]), 'floor': rgb(r[4]), 'accent': rgb(r[5]), 'ceil': rgb('e9e7e2'), 'lamp': (1, 1, .9), 'glass': (.5, .7, .8), 'name': (.9, .9, .9), 'way0': (.05, .1, .5), 'way1': (.05, .1, .5), 'exit': (0, .4, .1)}.get(n)
            if n == 'solid': v = at.data[p.loop_indices[0] if at.domain == 'CORNER' else p.vertices[0]].color; col = tuple(round(x, 2) for x in v[:3])
            k = tuple(col or (1, 0, 1))
            if k not in made: m = bpy.data.materials.new('x'); m.diffuse_color = (*k, 1); me.materials.append(m); made[k] = len(me.materials) - 1
            p.material_index = made[k]
    x = 0 if r[1] in '1' else -1.2; co.location = (x, 33, 1.75); t = mathutils.Vector((.6, 5, 2.0)); co.rotation_euler = (t - co.location).to_track_quat('-Z', 'Y').to_euler(); S.render.filepath = BAKU + '/Shots/bax/hall_%d.png' % i; bpy.ops.render.render(write_still=True); print('HALL', i, r[0])
