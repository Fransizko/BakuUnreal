# Pictures of metro shapes without Unreal, drawn like the game (one-sided faces): blender -b -P metro_see.py -- plan.json
# plan: {"parts":[[name,[x,y,z],turn,mirror]...],"views":[[file,[eye],[look],lens]...],"tint":{"wall":"d2c39c"}}  game metres, y up
import bpy, sys, json, os, math, mathutils
P = json.load(open(sys.argv[sys.argv.index('--') + 1], encoding='utf8')); BAKU = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace('\\', '/')
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; S.render.engine = 'BLENDER_WORKBENCH'; S.render.resolution_x, S.render.resolution_y = P.get('size', [1100, 700]); sh = S.display.shading; sh.light = 'STUDIO'; sh.color_type = 'VERTEX'; sh.show_backface_culling = True; sh.show_cavity = True; sh.cavity_type = 'BOTH'; sh.show_specular_highlight = True; S.display.render_aa = '8'; S.view_settings.view_transform = 'Standard'
S.world = bpy.data.worlds.new('w'); S.world.color = (.02, .02, .025)
def rgb(h): return tuple(int(h[i:i + 2], 16) / 255 for i in (0, 2, 4))
FLAT = {'lamp': (1, 1, .96), 'head': (1, 1, 1), 'glass': (.36, .42, .48), 'amber': (1, .7, .15), 'dest': (.28, .2, .05), 'led': (.03, .3, .08), 'line': (.92, .93, .9), 'name': (.05, .1, .45), 'way0': (.05, .1, .5), 'way1': (.05, .1, .5), 'exit': (.05, .4, .1), 'tunnel': (.12, .12, .12), 'ceil': (.9, .89, .86)}; FLAT.update({k: rgb(v) for k, v in P.get('tint', {}).items()})
made = {}
for name, at, turn, mirror in P['parts']:
    if name not in made:
        g = json.load(open(BAKU + '/Export/Metro/%s.gltf' % name)); b = open(BAKU + '/Export/Metro/%s.bin' % name, 'rb').read(); import struct; V = []; Fc = []; C = []
        for pr in g['meshes'][0]['primitives']:
            slot = g['materials'][pr['material']]['name'][2:]
            if slot == 'glass' and not P.get('glass', True): continue
            a = g['accessors']; off = lambda i: g['bufferViews'][a[i]['bufferView']]['byteOffset']; n = a[pr['attributes']['POSITION']]['count']; base = len(V)
            p = struct.unpack_from('<%df' % (n * 3), b, off(pr['attributes']['POSITION'])); c = struct.unpack_from('<%dB' % (n * 4), b, off(pr['attributes']['COLOR_0'])); V += [(p[i * 3], -p[i * 3 + 2], p[i * 3 + 1]) for i in range(n)]
            k = a[pr['indices']]['count']; ix = struct.unpack_from('<%dI' % k, b, off(pr['indices'])); Fc += [(ix[i] + base, ix[i + 1] + base, ix[i + 2] + base) for i in range(0, k, 3)]
            f = FLAT.get(slot); C += [(*(f if f else (c[i * 4] / 255, c[i * 4 + 1] / 255, c[i * 4 + 2] / 255)), 1) for i in range(n)]
        me = bpy.data.meshes.new(name); me.from_pydata(V, [], Fc); at_ = me.color_attributes.new('c', 'BYTE_COLOR', 'POINT'); at_.data.foreach_set('color_srgb', [x for q in C for x in q]); me.update(); made[name] = me
    me = made[name]
    if mirror:
        key = name + '_m'
        if key not in made: m2 = me.copy(); m2.transform(mathutils.Matrix.Scale(-1, 4, (0, 1, 0))); m2.flip_normals(); made[key] = m2
        me = made[key]
    o = bpy.data.objects.new(name, me); S.collection.objects.link(o); o.location = (at[0], -at[2], at[1]); o.rotation_euler = (0, 0, math.radians(turn))
c = bpy.data.cameras.new('c'); co = bpy.data.objects.new('c', c); S.collection.objects.link(co); S.camera = co; c.clip_start = .05; c.clip_end = 500
for f, e, l, lens in P['views']:
    c.lens = lens; e = mathutils.Vector((e[0], -e[2], e[1])); l = mathutils.Vector((l[0], -l[2], l[1])); co.location = e; co.rotation_euler = (l - e).to_track_quat('-Z', 'Y').to_euler(); S.render.filepath = BAKU + '/Shots/bax/' + f + '.png'; bpy.ops.render.render(write_still=True)
