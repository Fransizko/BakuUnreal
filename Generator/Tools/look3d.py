# Quick picture of finished tiles without Unreal: blender -b -P look3d.py -- <name,x,up,z,tx,tup,tz> ...   (heights above the ground; one side only, like the game)
import bpy, sys, json, os, struct, math, mathutils
BAKU = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace('\\', '/')   # project folder
E = BAKU + '/Export/'; R = json.load(open(BAKU + '/Generator/Tools/data/full/regions.json')); f = open(BAKU + '/Generator/Tools/data/full/terrain.bin', 'rb'); T = json.loads(f.read(256).split(b'\0')[0])
def gy(x, z):
    i = round((x - T['minX']) / T['G']); j = round((z - T['minZ']) / T['G']); f.seek(256 + 4 * (j * (T['NX'] + 1) + i)); return struct.unpack('<f', f.read(4))[0]
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; S.render.engine = 'BLENDER_EEVEE' if 'BLENDER_EEVEE' in [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items] else 'BLENDER_EEVEE_NEXT'
S.render.resolution_x, S.render.resolution_y = 1100, 640; S.eevee.taa_render_samples = 12; w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.55, .7, .95, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .8
s = bpy.data.lights.new('s', 'SUN'); s.energy = 3; so = bpy.data.objects.new('s', s); so.rotation_euler = (.8, .2, .6); S.collection.objects.link(so); c = bpy.data.cameras.new('c'); c.lens = 24; c.clip_end = 3000; c.clip_start = .1; co = bpy.data.objects.new('c', c); S.collection.objects.link(co); S.camera = co
got = set()
def load(i, j):
    if (i, j) in got: return
    got.add((i, j)); n = lambda v: ('m%d' % -v) if v < 0 else str(v)
    for r, kind in [(r, k) for r in R for k in ('City', 'Fine')]:
        p = E + 'R/%s/%s_%s_%s.gltf' % (r['id'], kind, n(i), n(j))
        if os.path.exists(p):
            g = json.load(open(p)); [b.update(uri='../R/%s/' % r['id'] + b['uri']) for b in g['buffers']]; [m.update(uri='../' + m['uri']) for m in g.get('images', [])]; q = E + '_v/%s_%s_%d.gltf' % (n(i), n(j), os.getpid()); json.dump(g, open(q, 'w')); a = set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=q); os.remove(q)
            for o in set(bpy.data.objects) - a:
                if o.parent is None: o.location = (o.location.x - 240 * i, o.location.y - 240 * j, o.location.z)
            if kind == 'Fine': return

for a in [v for v in sys.argv[sys.argv.index('--') + 1:]]:
    n, *v = a.split(','); x, u, z, tx, tu, tz = map(float, v); d = 150
    for i in range(math.floor((min(x, tx) - d) / 240), math.floor((max(x, tx) + d) / 240) + 1):
        for j in range(math.floor((min(z, tz) - d) / 240), math.floor((max(z, tz) + d) / 240) + 1): load(i, j)
    p = mathutils.Vector((-x, -z, gy(x, z) + u)); t = mathutils.Vector((-tx, -tz, gy(tx, tz) + tu)); co.location = p; co.rotation_euler = (t - p).to_track_quat('-Z', 'Y').to_euler(); S.render.filepath = BAKU + '/Shots/bax/%s.png' % n; bpy.ops.render.render(write_still=True); print('LOOK', n)
