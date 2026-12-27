# Bakı avtobusları, Blender ilə: blender.exe -b -P avtobus.py -- <bakubus|faiqoglu|sade> [şəkil]
# Ölçülər metrlə: x sağa (qapılar), y burna, z yuxarı. Çıxış: Export/Cars/Bus_<ad>.gltf (oyunun öz idxalı üçün) və istəsəniz şəkil.
import bpy, bmesh, math, json, sys, os, struct
from mathutils import Vector, Matrix
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.normpath(os.path.join(HERE, '..', '..', '..')); A = sys.argv[sys.argv.index('--') + 1:]; KIND = A[0]; RED = KIND == 'bakubus'
bpy.ops.wm.read_factory_settings(use_empty=True); SC = bpy.context.scene; M = 4096 / 12.2; PARTS = []
FRONT_AXLE, REAR_AXLE, WHEEL = 3.23, -2.67, .492

# ---------- səthlər. Adı 'rgb' ilə başlayan səthin rəngi təpə rəngi kimi yazılır
MATS = {}
def mat(name, rgb=(200, 200, 200), rough=.4, metal=0, alpha=1, emit=0, image=None):
    if name in MATS: return MATS[name]
    m = bpy.data.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']; c = [((v / 255) ** 2.2) for v in rgb]
    b.inputs['Base Color'].default_value = (*c, 1); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal
    if alpha < 1: b.inputs['Alpha'].default_value = alpha; m.surface_render_method = 'BLENDED'
    if emit: b.inputs['Emission Color'].default_value = (*c, 1); b.inputs['Emission Strength'].default_value = emit
    if image:
        t = m.node_tree.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(image); m.node_tree.links.new(t.outputs['Color'], b.inputs['Base Color'])
    m['rgb'] = list(rgb); m['gloss'] = int(max(0, min(255, (1 - rough) * 120))); MATS[name] = m; return m
def solid(r, g, b, rough=.45, metal=0): return mat('rgb_%d_%d_%d_%d' % (r, g, b, int(rough * 100)), (r, g, b), rough, metal)
SKIN = mat('A_bus', rough=.22, image=os.path.join(HERE, 'out', KIND + '.png')); GLASS = mat('A_glass', (16, 20, 24), .04); CLEAR = mat('A_clear', (70, 84, 90), .02, alpha=.32); LED0 = mat('A_led0', (255, 140, 30), .5, image=os.path.join(HERE, 'out', 'led_' + (KIND if KIND != 'sade' else 'faiqoglu') + '.png')); LED1 = mat('A_led1', (255, 140, 30), .5, emit=1.2); TAIL = mat('A_tail', (190, 14, 12), .15, emit=.25)
BLACK = solid(16, 17, 19, .35); RUBBER = solid(24, 24, 26, .8); WHITE = solid(236, 237, 239, .3); CHROME = solid(205, 208, 212, .12, 1); LAMP = solid(250, 250, 244, .05); AMBER = solid(240, 120, 20, .25); YELLOW = solid(240, 200, 20, .4); SEAT = solid(38, 62, 120, .8) if RED else solid(110, 48, 118, .8); GREYF = solid(96, 98, 102, .7); LIGHT = solid(210, 212, 214, .6)

def add(me, name='p', smooth=40, matrix=None):
    if matrix is not None: me.transform(matrix)
    o = bpy.data.objects.new(name, me); SC.collection.objects.link(o)
    for p in me.polygons: p.use_smooth = smooth > 0
    if smooth > 0: me.set_sharp_from_angle(angle=math.radians(smooth))
    PARTS.append(o); return o
def from_bm(bm, mats, name='p', smooth=40, matrix=None):
    me = bpy.data.meshes.new(name); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
    for m in mats: me.materials.append(m)
    return add(me, name, smooth, matrix)
def box(m, x0, x1, y0, y1, z0, z1, bevel=0, seg=2, matrix=None, name='box'):
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1); bmesh.ops.scale(bm, vec=(abs(x1 - x0), abs(y1 - y0), abs(z1 - z0)), verts=bm.verts); bmesh.ops.translate(bm, vec=((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2), verts=bm.verts)
    if bevel: bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bevel, segments=seg, profile=.6, affect='EDGES')
    return from_bm(bm, [m], name, 40, matrix)
def tube(m, pts, r, n=8, name='tube'):
    bm = bmesh.new(); rings = []; P = [Vector(p) for p in pts]
    for i, p in enumerate(P):
        d = ((P[min(i + 1, len(P) - 1)] - P[max(i - 1, 0)])).normalized(); u = d.cross(Vector((0, 0, 1)) if abs(d.z) < .9 else Vector((1, 0, 0))).normalized(); v = d.cross(u); rings.append([bm.verts.new(p + (u * math.cos(k / n * math.tau) + v * math.sin(k / n * math.tau)) * r) for k in range(n)])
    for a, b in zip(rings, rings[1:]):
        for k in range(n): bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]))
    bm.faces.new(rings[0]); bm.faces.new(rings[-1][::-1]); return from_bm(bm, [m], name, 60)
def disc(m, at, normal, r, depth=.02, n=20, dome=0):
    bm = bmesh.new(); q = Vector(normal).to_track_quat('Z', 'Y').to_matrix().to_4x4(); q.translation = Vector(at)
    if dome:
        bmesh.ops.create_uvsphere(bm, u_segments=n, v_segments=10, radius=r); bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z < -1e-4], context='VERTS'); bmesh.ops.scale(bm, vec=(1, 1, dome), verts=bm.verts)
    else: bmesh.ops.create_cone(bm, cap_ends=True, segments=n, radius1=r, radius2=r * .94, depth=depth)
    return from_bm(bm, [m], 'disc', 40, q)

# ---------- kuzov: hündürlüyə görə dəyişən yumru düzbucaqlı kəsiklər
TOP = 2.97; GLASS0, GLASS1 = (1.24, 2.46) if RED else (1.30, 2.62); WIND0, WIND1 = (1.22, 2.44) if RED else (1.14, 2.40)
DOORS = [(4.08, 5.36), (-.52, .84), (-5.02, -3.72)] if RED else [(4.10, 5.38), (.10, 1.40), (-5.10, -3.90)]
def width(z):
    w = 1.275 - max(0, z - 1.15) * .034 - max(0, .5 - z) * .10; r = .20
    if z > TOP - r: w -= r - math.sqrt(max(0, r * r - (z - TOP + r) ** 2))
    return w
def nose(z):
    lean = max(0, z - 1.05) ** 1.15 * (.115 if RED else .085); y = 6.0 - lean - max(0, .55 - z) * .22 - (0 if z > .95 else (.95 - z) * .02); r = .22
    if z > TOP - r: y -= (r - math.sqrt(max(0, r * r - (z - TOP + r) ** 2))) * 1.3
    return y
def tail(z):
    y = -5.98 + max(0, z - 1.4) * .035 + max(0, .5 - z) * .16; r = .18
    if z > TOP - r: y += r - math.sqrt(max(0, r * r - (z - TOP + r) ** 2))
    return y
SY = {-5.62, 5.40}
for a, b in DOORS: SY |= {a, b}
WINS_R, WINS_L = ([(-3.62, -2.2), (-2.12, -.62), (.94, 2.4), (2.48, 3.98)], [(-4.86, -3.44), (-3.36, -1.92), (-1.84, -.40), (-.32, 1.12), (1.20, 2.62), (2.70, 3.92), (4.02, 5.28)]) if RED else ([(-3.8, -2.3), (-2.22, .0), (1.5, 2.76), (2.84, 4.0)], [(-5.1, -3.6), (-3.52, -2.02), (-1.94, -.44), (-.36, 1.14), (1.22, 2.72), (2.80, 4.02), (4.12, 5.30)])
for a, b in WINS_R + WINS_L: SY |= {a, b}
k = -5.62
while k < 5.4:
    if min(abs(k - s) for s in SY) > .07: SY.add(round(k, 3))
    k += .16
SY = sorted(SY); SZ = {.28, .33, .38, .46, .55, .65, .75, .85, .95, 1.05, GLASS0, GLASS1, WIND0, WIND1, 2.52, 2.62, 2.70, TOP}
k = 1.4
while k < 2.4: SZ.add(round(k, 2)); k += .17
for i in range(1, 8): SZ.add(round(TOP - .20 + .20 * math.sin(i / 8 * math.pi / 2), 4))
SZ = [z for i, z in enumerate(sorted(SZ))]; SZ = [z for i, z in enumerate(SZ) if i == 0 or z - SZ[i - 1] > .012 or z == TOP]
def ring(z):
    w, yf, yr = width(z), nose(z), tail(z); rf, rr, bow = (.30 if RED else .26), .20, (.13 if RED else .10); P = []
    for y in SY: P.append((w, y))
    F = lambda x: yf - bow * (abs(x) / w) ** 2.4
    cy = F(w - rf) - rf
    for i in range(0, 8): a = i / 8 * math.pi / 2; P.append((w - rf + rf * math.cos(a), max(cy, 5.41) + rf * math.sin(a) if cy + rf * math.sin(a) < 5.42 else cy + rf * math.sin(a)))
    for i in range(19): x = (w - rf) * (1 - i / 9); P.append((x, F(x)))
    for i in range(7, -1, -1): a = i / 8 * math.pi / 2; P.append((-(w - rf + rf * math.cos(a)), max(cy, 5.41) + rf * math.sin(a) if cy + rf * math.sin(a) < 5.42 else cy + rf * math.sin(a)))
    for y in reversed(SY): P.append((-w, y))
    for i in range(1, 6): a = i / 6 * math.pi / 2; P.append((-(w - rr + rr * math.cos(a)), yr + rr - rr * math.sin(a)))
    for i in range(9): x = -(w - rr) * (1 - i / 4); P.append((x, yr))
    for i in range(5, 0, -1): a = i / 6 * math.pi / 2; P.append((w - rr + rr * math.cos(a), yr + rr - rr * math.sin(a)))
    return P
bm = bmesh.new(); R = [[bm.verts.new((x, y, z)) for x, y in ring(z)] for z in SZ]; n = len(R[0])
for a, b in zip(R, R[1:]):
    for i in range(n): bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
capB = bm.faces.new(R[0][::-1]); capT = bm.faces.new(R[-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); uv = bm.loops.layers.uv.new('UV')
MI = {'skin': 0, 'glass': 1, 'clear': 2, 'hole': 3, 'black': 4, 'roof': 5}
def inside(v, L): return any(a - .001 < v < b + .001 for a, b in L)
for f in bm.faces:
    c, N = f.calc_center_median(), f.normal; side = abs(N.x) > .72 and abs(c.x) > .9; right = c.x > 0; k = 'skin'
    if f == capB: k = 'black'
    elif f == capT: k = 'roof'
    elif side and right and any(a < c.y < b for a, b in DOORS) and .38 < c.z < 2.52: k = 'hole'
    elif side and GLASS0 < c.z < GLASS1 and inside(c.y, WINS_R if right else WINS_L): k = 'glass'
    elif N.y > .30 and c.y > 5 and WIND0 < c.z < WIND1: k = 'clear'
    elif N.y > .5 and c.y > 5 and WIND1 < c.z < 2.80: k = 'glass'
    elif N.y < -.9 and 1.5 < c.z < 2.40 and abs(c.x) < .95: k = 'glass'
    elif N.z > .75: k = 'roof'
    f.material_index = MI[k]; face = 'F' if N.y > .62 else 'A' if N.y < -.62 else 'R' if c.x > 0 else 'L'
    for l in f.loops:
        x, y, z = l.vert.co; px, py = {'R': ((y + 6.1) * M, 0), 'L': ((6.1 - y) * M, 1024), 'F': ((1.4 - x) * M, 2048), 'A': (1024 + (x + 1.4) * M, 2048)}[face]; l[uv].uv = (px / 4096, 1 - (py + (3.25 - z) * M) / 4096)
me = bpy.data.meshes.new('body'); bm.to_mesh(me); bm.free()
for m in (SKIN, GLASS, CLEAR, mat('bosluq'), BLACK, WHITE): me.materials.append(m)
body = add(me, 'body', 32)
# təkər yuvaları
for y in (FRONT_AXLE, REAR_AXLE):
    for s in (-1, 1):
        q = bmesh.new(); bmesh.ops.create_cone(q, cap_ends=True, segments=44, radius1=.60, radius2=.60, depth=.62); t = bpy.data.meshes.new('cut'); q.to_mesh(t); q.free(); t.materials.append(BLACK); o = bpy.data.objects.new('cut', t); o.matrix_world = Matrix.Translation((s * 1.17, y, WHEEL + .02)) @ Matrix.Rotation(math.pi / 2, 4, 'Y'); SC.collection.objects.link(o)
        d = body.modifiers.new('b', 'BOOLEAN'); d.operation = 'DIFFERENCE'; d.object = o; d.solver = 'EXACT'; d.material_mode = 'TRANSFER'
dg = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(body.evaluated_get(dg)); body.modifiers.clear(); body.data = me
for o in [o for o in SC.objects if o.name.startswith('cut')]: bpy.data.objects.remove(o)
bm = bmesh.new(); bm.from_mesh(me); HOLE = [m.name for m in me.materials].index('bosluq'); bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.material_index == HOLE], context='FACES'); bm.to_mesh(me); bm.free(); me.set_sharp_from_angle(angle=math.radians(32))
for y in (FRONT_AXLE, REAR_AXLE):
    for s in (-1, 1): tube(RUBBER, [(s * (width(WHEEL + .6 * math.sin(a)) + .004), y + .605 * math.cos(a), WHEEL + .02 + .605 * math.sin(a)) for a in [i / 24 * (math.pi + .5) - .25 for i in range(25)]], .018, 6)

# ---------- pəncərə arakəsmələri, yan markerlər, üfüqi xətlər
for s, W in ((1, WINS_R), (-1, WINS_L)):
    x = s * (width(1.9) + .002)
    for a, b in W:
        for y in (a, b): tube(BLACK, [(s * (width(z) + .001), y, z) for z in (GLASS0, 1.7, 2.1, GLASS1)], .011, 4)
        if b - a > 1.2 and (W.index((a, b)) % 2 == 0): tube(BLACK, [(s * (width(2.12) + .002), a + .04, 2.12), (s * (width(2.12) + .002), b - .04, 2.12)], .010, 4)
    for y in (-5.3, -3.5, -1.6, .2, 2.05, 4.0): 
        if s < 0 or not inside(y, DOORS): box(AMBER, s * 1.262, s * 1.282, y - .055, y + .055, .62, .675, .006)
if RED: # reklam lövhəsinin çərçivəsi
    x = -(width(.85) + .010)
    for a0, a1, z0, z1 in ((-1.64, .94, .485, .515), (-1.64, .94, 1.155, 1.185), (-1.64, -1.60, .485, 1.185), (.90, .94, .485, 1.185)): box(BLACK, x - .012, x + .012, a0, a1, z0, z1, .004)

# ---------- qapılar: iki tay, çərçivə, şəffaf şüşə, sarı tutacaq
def leaf(y0, y1, fr):
    z0, z1, t = .36, 2.50, .055; x = lambda z: width(z) - .022
    def bar(a0, a1, b0, b1):
        bm = bmesh.new(); V = [bm.verts.new((x(z) + d, y, z)) for d in (0, -.035) for y, z in ((a0, b0), (a1, b0), (a1, b1), (a0, b1))]
        for q in ((0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)): bm.faces.new([V[i] for i in q])
        from_bm(bm, [fr], 'leaf', 0)
    bar(y0, y0 + t, z0, z1); bar(y1 - t, y1, z0, z1); bar(y0, y1, z0, z0 + .09); bar(y0, y1, z1 - .07, z1)
    bm = bmesh.new(); V = [bm.verts.new((x(z) - .018, y, z)) for y, z in ((y0 + t, z0 + .09), (y1 - t, z0 + .09), (y1 - t, z1 - .07), (y0 + t, z1 - .07))]; bm.faces.new(V); o = from_bm(bm, [CLEAR], 'pane', 0)
    if o.data.polygons[0].normal.x < 0: o.data.flip_normals()
    tube(YELLOW, [(x(.9) - .07, (y0 + y1) / 2 - .16, .85), (x(1.3) - .09, (y0 + y1) / 2, 1.15), (x(1.7) - .07, (y0 + y1) / 2 + .16, 1.55)], .016, 6)
for i, (a, b) in enumerate(DOORS):
    fr = (solid(38, 150, 62, .35) if i == 0 else solid(178, 28, 40, .35)) if RED else BLACK; m = (a + b) / 2; leaf(a + .02, m - .006, fr); leaf(m + .006, b - .02, fr); box(BLACK, width(2.5) - .05, width(2.5) + .006, a, b, 2.505, 2.54, .004); box(solid(150, 152, 156, .4), width(.36) - .06, width(.36) + .004, a, b, .335, .36, .004)
    for y in (a + .33, b - .33): # stikerlər
        for z in ((1.92, 1.02) if not RED else (1.5,)):
            c = solid(34, 160, 80, .5) if i == 0 else solid(205, 32, 44, .5); X = width(z) - .034; disc(WHITE, (X, y, z), (1, 0, 0), .085, .004, 22); disc(c, (X + .003, y, z), (1, 0, 0), .074, .004, 22)
            if i == 0: box(WHITE, X + .004, X + .008, y - .012, y + .012, z - .045, z + .02); box(WHITE, X + .004, X + .008, y - .032, y + .032, z + .012, z + .034, matrix=None)
            else: box(WHITE, X + .004, X + .008, y - .05, y + .05, z - .014, z + .014)

# ---------- ön üz: lövhə, silgəclər, güzgülər, faralar
def on_nose(x, z, out=0):
    w = width(z); rf, bow = (.30 if RED else .26), (.13 if RED else .10); F = lambda q: nose(z) - bow * (abs(q) / w) ** 2.4; e = w - rf
    if abs(x) <= e: d = Vector((bow * 2.4 * abs(x) ** 1.4 / w ** 2.4 * (1 if x > 0 else -1), 1, .06)).normalized(); return Vector((x, F(x), z)) + d * out, d
    a = math.acos(min(1, (abs(x) - e) / rf)); s = 1 if x > 0 else -1; d = Vector((s * math.cos(a), math.sin(a), 0)); return Vector((s * (e + rf * math.cos(a)), F(e) - rf + rf * math.sin(a), z)) + d * out, d
def strip(m, x0, x1, z0, z1, out, n=14, uvs=True, name='strip'):
    bm = bmesh.new(); u = bm.loops.layers.uv.new('UV'); T = [[bm.verts.new(on_nose(x0 + (x1 - x0) * i / n, z, out)[0]) for i in range(n + 1)] for z in (z0, z1)]
    for i in range(n):
        f = bm.faces.new((T[0][i + 1], T[0][i], T[1][i], T[1][i + 1]))
        for l, (a, b) in zip(f.loops, (((i + 1) / n, 0), (i / n, 0), (i / n, 1), ((i + 1) / n, 1))): l[u].uv = (1 - a, b)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free(); me.materials.append(m); return add(me, name, 0)
strip(LED0, -.80, .80, 2.50, 2.74, .012)
strip(BLACK, -1.16, 1.16, WIND0 - .05, WIND0 + .02, .010); strip(BLACK, -1.12, 1.12, WIND1 - .012, WIND1 + .02, .008)
for s in (-1, 1): # silgəclər
    a, _ = on_nose(s * .62 - .1, WIND0 - .04, .05); b, _ = on_nose(s * .30 - .28, WIND0 + .26, .035); c, _ = on_nose(s * .30 + .34, WIND0 + .10, .035); tube(BLACK, [a, (a + b) / 2 + Vector((0, .03, 0)), (b + c) / 2], .013, 6); tube(RUBBER, [on_nose(s * .34 + (i / 6 - .5) * .95, WIND0 + .10 + (i / 6) * .16, .022)[0] for i in range(7)], .012, 5); disc(BLACK, a, (0, 1, .2), .035, .05, 12)
for s in (-1, 1): # güzgülər
    top = 2.56 if RED else 2.52; p, d = on_nose(s * 1.12, top, .0)
    if RED: tube(BLACK, [p, p + Vector((s * .10, .16, .05)), p + Vector((s * .22, .30, .06)), p + Vector((s * .30, .36, -.02)), p + Vector((s * .31, .37, -.14))], .036, 10); h = p + Vector((s * .31, .37, -.36)); box(BLACK, h.x - .12, h.x + .12, h.y - .07, h.y + .07, h.z - .25, h.z + .22, .05, 4); box(CHROME, h.x - .095, h.x + .095, h.y - .078, h.y - .070, h.z - .21, h.z + .18, .003)
    else: tube(BLACK, [p + Vector((0, 0, .06)), p + Vector((s * .10, .10, .10)), p + Vector((s * .20, .17, .06)), p + Vector((s * .21, .18, -.06))], .020, 8); tube(BLACK, [p + Vector((0, 0, -.10)), p + Vector((s * .12, .10, -.06)), p + Vector((s * .20, .17, -.10))], .016, 8); h = p + Vector((s * .21, .18, -.32)); box(BLACK, h.x - .125, h.x + .125, h.y - .085, h.y + .085, h.z - .26, h.z + .24, .075, 5); box(CHROME, h.x - .095, h.x + .095, h.y - .093, h.y - .085, h.z - .20, h.z + .18, .003); disc(BLACK, p + Vector((-s * .12, .12, .10)), (0, .5, -1), .09, .03, 18)
def lamp(x, z, r, out=.0, m=LAMP):
    p, d = on_nose(x, z, out); disc(BLACK, p, d, r * 1.35, .016, 24); disc(CHROME, p + d * .004, d, r * 1.12, .018, 24); disc(m, p + d * .008, d, r * .92, dome=.42, n=18)
def slab(m, pts, out, thick=.012): # üzün üstündə dəqiq formalı nazik parça
    bm = bmesh.new(); V = [bm.verts.new(on_nose(x, z, out)[0]) for x, z in pts]; f = bm.faces.new(V); bmesh.ops.triangulate(bm, faces=[f]); me = bpy.data.meshes.new('slab'); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free(); me.materials.append(m); o = add(me, 'slab', 0)
    if sum(p.normal.y for p in me.polygons) < 0: me.flip_normals()
    return o
for s in (-1, 1):
    if RED:
        lamp(s * 1.045, .785, .056); lamp(s * 1.035, .645, .056); lamp(s * 1.05, .385, .050); lamp(s * .93, .82, .018, m=AMBER)
        for i in range(5): tube(solid(70, 74, 82, .3), [on_nose(s * (.80 + .03 * k), .57 + i * .05 + .014 * k, .004)[0] for k in range(4)], .006, 5)
        disc(BLACK, on_nose(s * .06 - .0, 2.83, .004)[0], (0, 1, .3), .02, .02, 10) if s > 0 else None
    else:
        lamp(s * 1.00, .705, .062); lamp(s * .83, .665, .050); lamp(s * 1.19, .775, .034, m=AMBER); lamp(s * 1.14, .42, .045)
        for i in range(6): p, d = on_nose(s * (.755 - i * .045), .635 - i * .004, .004); disc(LAMP, p, d, .014, .012, 10)
        # ağ şaquli künc zolağı
        slab(WHITE, [(s * 1.215, WIND0 + .10), (s * 1.245, WIND0 + .12), (s * 1.205, 2.44), (s * 1.175, 2.44)], .008)
bar = [on_nose(x / 10 * 1.05, .975 if RED else .97, .006)[0] for x in range(-10, 11)]

# ---------- arxa: işıqlar, nömrə lövhəsi, buraxılış
for s in (-1, 1):
    for z, m, r in ((1.30, TAIL, .058), (1.16, TAIL, .058), (1.02, AMBER, .050), (.90, LAMP, .042)) if not RED else ((1.34, TAIL, .062), (1.19, AMBER, .055), (1.05, TAIL, .062), (.92, LAMP, .045)): y = tail(z); disc(BLACK, (s * 1.02, y, z), (0, -1, 0), r * 1.3, .018, 22); disc(m, (s * 1.02, y - .008, z), (0, -1, 0), r, dome=.35, n=18)
    box(TAIL, s * 1.02 - .05, s * 1.02 + .05, tail(2.7) - .02, tail(2.7) + .02, 2.66, 2.70, .008)
me = bpy.data.meshes.new('led1'); y = tail(2.6) - .012; me.from_pydata([(.30, y, 2.50), (-.30, y, 2.50), (-.30, y + .006, 2.72), (.30, y + .006, 2.72)], [], [(0, 1, 2, 3)]); me.uv_layers.new(name='UV')
for l, q in zip(me.uv_layers[0].data, ((1, 0), (0, 0), (0, 1), (1, 1))): l.uv = q
me.materials.append(LED1); o = add(me, 'led1', 0)
if o.data.polygons[0].normal.y > 0: o.data.flip_normals()
me = bpy.data.meshes.new('leds'); X = width(2.3) + .006; me.from_pydata([(X, 2.62, 2.18), (X, 3.92, 2.18), (width(2.42) + .006, 3.92, 2.40), (width(2.42) + .006, 2.62, 2.40)], [], [(0, 1, 2, 3)]); me.uv_layers.new(name='UV')
for l, q in zip(me.uv_layers[0].data, ((0, 0), (1, 0), (1, 1), (0, 1))): l.uv = q
me.materials.append(LED0); o = add(me, 'leds', 0)
if o.data.polygons[0].normal.x < 0: o.data.flip_normals()

# ---------- dam
def pod(m, x, y0, y1, z0, z1, slope0, slope1, inset, bev=.07, sideuv=None):
    bm = bmesh.new(); V = [bm.verts.new(p) for p in ((-x, y0, z0), (x, y0, z0), (x, y1, z0), (-x, y1, z0), (-x + inset, y0 + slope0, z1), (x - inset, y0 + slope0, z1), (x - inset, y1 - slope1, z1), (-x + inset, y1 - slope1, z1))]
    for q in ((3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)): bm.faces.new([V[i] for i in q])
    bmesh.ops.bevel(bm, geom=[e for e in bm.edges if min(v.co.z for v in e.verts) > z0 + .01], offset=bev, segments=4, profile=.6, affect='EDGES'); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); u = bm.loops.layers.uv.new('UV')
    for f in bm.faces:
        if sideuv and abs(f.normal.x) > .8:
            f.material_index = 1
            for l in f.loops: v = l.vert.co; t = (v.y - y0) / (y1 - y0); t = t if f.normal.x > 0 else 1 - t; l[u].uv = ((2048 + 2048 * (t if f.normal.x < 0 else 1 - (1 - t))) / 4096, 1 - (2600 + 300 * (1 - (v.z - z0) / (z1 - z0))) / 4096)
    me = bpy.data.meshes.new('pod'); bm.to_mesh(me); bm.free(); me.materials.append(m); me.materials.append(SKIN); return add(me, 'pod', 35)
if RED:
    pod(WHITE, 1.02, -.55, 4.55, TOP - .05, TOP + .46, .55, .95, .12, .10, True); pod(WHITE, .86, -3.1, -.85, TOP - .05, TOP + .17, .10, .10, .05, .05); pod(WHITE, .80, -5.55, -3.5, TOP - .05, TOP + .22, .10, .16, .06, .05); pod(LIGHT, .5, -2.6, -1.5, TOP + .16, TOP + .21, .03, .03, .02, .015)
    box(solid(168, 170, 174, .6), -.62, .62, 3.80, 4.20, TOP + .20, TOP + .23, 0)
else:
    pod(WHITE, .92, -.4, 2.3, TOP - .05, TOP + .17, .18, .18, .08, .06); pod(WHITE, .70, -4.4, -2.9, TOP - .05, TOP + .13, .08, .08, .05, .04); pod(LIGHT, .30, 3.4, 4.0, TOP - .02, TOP + .06, .03, .03, .02, .02); pod(LIGHT, .30, -1.9, -1.3, TOP - .02, TOP + .06, .03, .03, .02, .02)
    for s in (-1, 1): disc(BLACK, (s * .10, nose(TOP - .05) - .10, TOP + .02), (0, 0, 1), .03, .05, 12)

# ---------- salon: ön şüşədən və qapılardan görünür
box(GREYF, -1.18, 1.18, -5.7, 5.55, .34, .37); box(LIGHT, -1.10, 1.10, -5.6, 5.5, 2.60, 2.63)
box(BLACK, -1.10, 1.10, 5.22, 5.70, .75, 1.21, .06, 3); box(solid(60, 62, 66, .5), -1.0, -.20, 5.02, 5.42, 1.0, 1.30, .06, 3); box(solid(28, 90, 150, .3), -.52, -.30, 5.05, 5.08, 1.30, 1.46, .01); box(solid(196, 200, 205, .4), .28, .50, 5.10, 5.24, 1.18, 1.52, .03, 3); box(LIGHT, -1.05, .15, 4.02, 4.06, .40, 1.95, .01)
bm = bmesh.new(); st = Matrix.Translation((-.60, 4.92, 1.34)) @ Matrix.Rotation(math.radians(-28), 4, 'X')
for i in range(25): pass
tube(BLACK, [st @ Vector((.225 * math.cos(i / 20 * math.tau), .225 * math.sin(i / 20 * math.tau), 0)) for i in range(21)], .015, 6); tube(BLACK, [st @ Vector((0, 0, 0)), st @ Vector((0, .06, -.5))], .03, 8); bm.free()
def seat(x, y, z=.37, m=SEAT): box(m, x - .21, x + .21, y - .22, y + .20, z + .38, z + .47, .03, 2); box(m, x - .21, x + .21, y - .27, y - .20, z + .45, z + 1.05, .03, 2); box(GREYF, x - .16, x + .16, y - .10, y + .10, z, z + .38)
seat(-.60, 4.40, .62, BLACK); box(BLACK, -.74, -.46, 4.13, 4.20, 1.66, 1.92, .04, 3)
for y in (2.75, 1.95, -1.2, -2.0, -2.8, -3.6, -4.4, -5.2):
    for x in (-.92, -.46): seat(x, y)
    if not any(a - .35 < y < b + .35 for a, b in DOORS): seat(.92, y); seat(.46, y)
for x, y in ((.55, 4.05), (-.2, 3.2), (.55, 1.3), (.55, -.6), (-.2, .4), (.55, -3.6), (-.2, -1.6)): tube(YELLOW, [(x, y, .37), (x, y, 2.6)], .017, 7)
for x in (-.55, .55): tube(YELLOW, [(x, -5.2, 2.18), (x, 4.0, 2.18)], .015, 6)
box(solid(215, 218, 222, .5), -.98, -.10, 5.42, 5.45, 2.12, 2.42, .01) # günlük
box(RUBBER, -1.0, 1.0, -5.3, 5.3, .22, .30) # alt

# ---------- təkərlər (yalnız şəkil üçün: oyunda ayrıca fırlanır)
def wheels():
    keep = list(PARTS)
    for y in (FRONT_AXLE, REAR_AXLE):
        for s in (-1, 1):
            q = Matrix.Translation((s * 1.10, y, WHEEL)) @ Matrix.Rotation(s * math.pi / 2, 4, 'Y')
            for m, r0, r1, z0, z1 in ((RUBBER, WHEEL, WHEEL, -.13, .11), (RUBBER, WHEEL, .44, .11, .14), (CHROME, .315, .30, .11, .150), (solid(120, 123, 128, .35, 1), .25, .25, .11, .154), (CHROME, .215, .20, .11, .166), (CHROME, .115, .095, .11, .235)):
                bm = bmesh.new(); bmesh.ops.create_cone(bm, cap_ends=True, segments=40, radius1=r0, radius2=r1, depth=z1 - z0); bmesh.ops.translate(bm, vec=(0, 0, (z0 + z1) / 2), verts=bm.verts); from_bm(bm, [m], 'wheel', 35, q)
            for i in range(10): a = i / 10 * math.tau; disc(solid(150, 153, 158, .3, 1), q @ Vector((.168 * math.cos(a), .168 * math.sin(a), .172)), (s, 0, 0), .017, .03, 8)
    extra = [o for o in PARTS if o not in keep]; return extra

# ---------- oyunun oxuduğu fayl: hər səth ayrıca, y yuxarı, burun +z
def export(far=False):
    S = {}; tris = 0; dg = None
    if far: # uzaqdan görünən yüngül nüsxə: salon və xırda hissələr yoxdur
        for o in PARTS:
            if len(o.data.polygons) > 60: d = o.modifiers.new('d', 'DECIMATE'); d.ratio = .10 if o.name == 'body' else .3
        dg = bpy.context.evaluated_depsgraph_get()
    for o in PARTS:
        big = max(o.dimensions)
        if far and (o.name.startswith(('disc', 'tube', 'leaf')) or o.name.startswith('box') and big < .5): continue
        me = o.evaluated_get(dg).to_mesh() if far else o.data; me.calc_loop_triangles(); uv = me.uv_layers.active.data if me.uv_layers else None; N = me.corner_normals
        for t in me.loop_triangles:
            m = me.materials[t.material_index] if me.materials else BLACK; key = 'A_solid' if m.name.startswith('rgb_') else m.name; g = S.setdefault(key, {'p': [], 'n': [], 'u': [], 'c': [], 'i': [], 'map': {}}); rgb = m['rgb'] if key == 'A_solid' else (255, 255, 255); tris += 1
            for l in t.loops:
                v = o.matrix_world @ me.vertices[me.loops[l].vertex_index].co; n = N[l].vector; q = uv[l].uv if uv else (0, 0); k = (round(v.x, 4), round(v.y, 4), round(v.z, 4), round(n.x, 2), round(n.y, 2), round(n.z, 2), round(q[0], 5), round(q[1], 5), tuple(rgb), m['gloss']); j = g['map'].get(k)
                if j is None: j = g['map'][k] = len(g['p']) // 3; g['p'] += [-v.x, v.z, v.y]; g['n'] += [-n.x, n.z, n.y]; g['u'] += [q[0], 1 - q[1]]; g['c'] += [*map(int, rgb), m['gloss']]
                g['i'].append(j)
    buf = b''; views = []; acc = []; prims = []; mats = []
    def put(fmt, data, ct, ty, n):
        nonlocal buf
        b = struct.pack('<%d%s' % (len(data), fmt), *data); views.append({'buffer': 0, 'byteOffset': len(buf), 'byteLength': len(b)}); buf += b + b'\0' * (-len(b) % 4); acc.append({'bufferView': len(views) - 1, 'componentType': ct, 'count': len(data) // n, 'type': ty}); return len(acc) - 1
    for k, g in S.items(): mats.append({'name': k}); prims.append({'attributes': {'POSITION': put('f', g['p'], 5126, 'VEC3', 3), 'NORMAL': put('f', g['n'], 5126, 'VEC3', 3), 'TEXCOORD_0': put('f', g['u'], 5126, 'VEC2', 2), 'COLOR_0': put('B', g['c'], 5121, 'VEC4', 4)}, 'indices': put('I', g['i'], 5125, 'SCALAR', 1), 'material': len(mats) - 1})
    f = os.path.join(ROOT, 'Export', 'Cars', 'Bus_' + ('plain' if KIND == 'sade' else KIND) + ('_far' if far else '')); open(f + '.bin', 'wb').write(buf); json.dump({'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0}], 'meshes': [{'primitives': prims}], 'materials': mats, 'accessors': acc, 'bufferViews': views, 'buffers': [{'uri': os.path.basename(f) + '.bin', 'byteLength': len(buf)}]}, open(f + '.gltf', 'w')); print('AVTOBUS', KIND, 'ucbucaq', tris, {k: len(g['i']) // 3 for k, g in S.items()})
if '-yaz' in A: export(); export(True)

# ---------- şəkil
P = [a for a in A[1:] if a.endswith('.png')]
if P:
    wheels(); G = mat('yer', (150, 150, 146), .85); me = bpy.data.meshes.new('g'); me.from_pydata([(-60, -60, 0), (60, -60, 0), (60, 60, 0), (-60, 60, 0)], [], [(0, 1, 2, 3)]); me.materials.append(G); SC.collection.objects.link(bpy.data.objects.new('g', me))
    w = bpy.data.worlds.new('w'); SC.world = w; w.use_nodes = True; nt = w.node_tree; sky = nt.nodes.new('ShaderNodeTexSky'); sky.sun_elevation = math.radians(38); sky.sun_rotation = math.radians(float(os.environ.get('GUN', '150'))); sky.sun_intensity = .35; nt.links.new(sky.outputs[0], nt.nodes['Background'].inputs[0]); nt.nodes['Background'].inputs[1].default_value = .16
    L = bpy.data.lights.new('s', 'SUN'); L.energy = 2.3; L.angle = .02; s = bpy.data.objects.new('s', L); s.rotation_euler = (math.radians(48), 0, math.radians(float(os.environ.get('GUN', '150')) + 0)); SC.collection.objects.link(s)
    SC.render.engine = 'CYCLES'; SC.cycles.samples = 48; SC.cycles.use_denoising = True; SC.render.resolution_x = 1500; SC.render.resolution_y = 900; SC.view_settings.view_transform = 'Standard'; SC.view_settings.exposure = -.35
    try:
        pr = bpy.context.preferences.addons['cycles'].preferences; pr.compute_device_type = 'OPTIX'; pr.get_devices(); [setattr(d, 'use', True) for d in pr.devices]; SC.cycles.device = 'GPU'
    except Exception as e: print('CPU', e)
    cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); SC.collection.objects.link(cam); SC.camera = cam; cam.data.lens = 38
    VIEWS = {'sol': ((-7.4, 11.6, 1.75), (-.1, 1.9, 1.45)), 'sag': ((7.4, 11.0, 1.55), (.2, 1.9, 1.40)), 'arxa': ((6.6, -11.5, 2.6), (0, -1.6, 1.5)), 'ust': ((-9.5, 9.5, 7.5), (0, .4, 1.4))}
    for v in (os.environ.get('BAX', 'sol').split(',')): a, b = VIEWS[v]; cam.location = a; cam.rotation_euler = (Vector(b) - Vector(a)).to_track_quat('-Z', 'Y').to_euler(); SC.render.filepath = P[0].replace('.png', '_' + v + '.png'); bpy.ops.render.render(write_still=True)
