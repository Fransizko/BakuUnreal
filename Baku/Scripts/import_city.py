# Brings the exported city into the project. Run by the editor without a window:
#   UnrealEditor-Cmd.exe Baku.uproject -run=pythonscript -script="Scripts/import_city.py bayil"
# Game space (x east, y up, z north, metres) becomes Unreal (-x, z, y) in centimetres.
import unreal, json, os, sys, csv, time, math, importlib, hashlib
sys.path.insert(0, os.path.join(unreal.SystemLibrary.get_project_directory(), 'Scripts')); import surfaces; importlib.reload(surfaces)
ROOT = os.path.normpath(os.path.join(unreal.SystemLibrary.get_project_directory(), '..', 'Export'))
AREA = {'bayil': (-1000, 700, -3000, -1300), 'all': (-1e9, 1e9, -1e9, 1e9)}[sys.argv[1] if len(sys.argv) > 1 else 'bayil']
ARG = sys.argv[1:]; MODE = ARG[1] if len(ARG) > 1 else 'map'   # prep: pictures and surfaces; part <i> <n>: a share of the meshes; map: everything that is left, then the map
A = unreal.AssetToolsHelpers.get_asset_tools(); L = unreal.EditorAssetLibrary; ME = unreal.MaterialEditingLibrary; t0 = time.time()
def say(*a): unreal.log('BAKU ' + ' '.join(str(x) for x in a) + '  [%.0f s]' % (time.time() - t0))
manifest = json.load(open(os.path.join(ROOT, 'manifest.json'), encoding='utf-8')); table = json.load(open(os.path.join(ROOT, 'Data', 'materials.json'), encoding='utf-8'))
x0, x1, z0, z1 = AREA; S = manifest['tileSize']
tiles = [t for t in manifest['tiles'] if t['origin'][0] + S > x0 and t['origin'][0] < x1 and t['origin'][2] + S > z0 and t['origin'][2] < z1]
near = lambda o: x0 - 1500 < o[0] < x1 + 1500 and z0 - 1500 < o[2] < z1 + 3000
marks = [l for l in manifest['landmarks'] if near(l['origin'])]
files = [t['file'] for t in tiles] + [t['far'] for t in tiles[:60] if t.get('far')] + [l['file'] for l in marks] + [p['mesh'] for p in manifest['props'].values()] + [k + c['id'] + '.gltf' for c in manifest.get('cars', []) for k in ('Car_', 'Wheel_')] + ['Room_' + r['name'] + '.gltf' for r in manifest.get('rooms', [])]
used = set()
for f in files:
    for m in json.load(open(os.path.join(ROOT, f), encoding='utf-8')).get('materials', []): used.add(m['name'])
WORLD = os.path.isdir(os.path.join(ROOT, 'R'))   # the streets and houses are kept by ABakuWorld (import_world.py); the map holds only the sky, the sea and the landmarks
if WORLD: used |= {k for k, d in table.items() if not d.get('base') or os.path.exists(os.path.join(ROOT, 'Textures', d['base']))}; tiles = []
say('tiles', len(tiles), 'landmarks', len(marks), 'materials', len(used))
# ---- textures, each once
want = {f: '_nor_' in f for f in ('skyFull.png', 'mapFull.png', 'ground.png', 'bakuSatellite.png', 'bakuSkySat.jpg', 'leafy_grass_Diffuse.jpg', 'leafy_grass_nor_gl.jpg', 'concrete_pavement_Diffuse.jpg', 'concrete_pavement_nor_gl.jpg', 'clean_asphalt_Diffuse.jpg', 'clean_asphalt_nor_gl.jpg')}
for n in used:
    for k in ('base', 'bump'):
        if table[n].get(k): want[table[n][k]] = want.get(table[n][k], False) or k == 'bump'
tname = lambda f: 'T_' + ''.join(c if c.isalnum() or c == '_' else '_' for c in os.path.splitext(f)[0])
tasks = []; BIG = ('skyFull.png', 'mapFull.png'); bigmark = os.path.join(unreal.SystemLibrary.get_project_directory(), 'Saved', 'big_pics.json'); bigwas = json.load(open(bigmark)) if os.path.exists(bigmark) else {}; bignow = {f: hashlib.md5(open(os.path.join(ROOT, 'Textures', f), 'rb').read()).hexdigest() for f in BIG}   # these two change with the size of the city
for f in want:
    if L.does_asset_exist('/Game/Textures/' + tname(f)) and not (f in BIG and bigwas.get(f) != bignow[f]): continue
    t = unreal.AssetImportTask(); t.set_editor_property('filename', os.path.join(ROOT, 'Textures', f)); t.set_editor_property('destination_path', '/Game/Textures'); t.set_editor_property('destination_name', tname(f)); t.set_editor_property('automated', True); t.set_editor_property('save', False); t.set_editor_property('replace_existing', True); tasks.append(t)
A.import_asset_tasks(tasks)
for f, bump in want.items():
    if not any(x.get_editor_property('filename').endswith(f) for x in tasks): continue
    t = unreal.load_asset('/Game/Textures/' + tname(f))
    if not t: unreal.log_error('BAKU no texture ' + f); continue
    if f == 'mapFull.png': t.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS); t.set_editor_property('never_stream', True)
    if f == 'skyFull.png': t.set_editor_property('srgb', False); t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_BC7); t.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS); t.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP); t.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP); t.set_editor_property('never_stream', True)
    if bump:
        t.set_editor_property('srgb', False); t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property('flip_green_channel', True)
    L.save_loaded_asset(t, False)
open(bigmark, 'w').write(json.dumps(bignow))
# one stack with a small copy of every wall, roof and pavement picture, for the distant city
far = json.load(open(os.path.join(ROOT, 'Data', 'far.json'), encoding='utf-8')); stack = '/Game/Textures/T_farStack2'
if not L.does_asset_exist(stack) or not unreal.load_asset(stack).get_editor_property('source_textures') or len(unreal.load_asset(stack).get_editor_property('source_textures')) != len(far):
    tasks = []
    for k in range(len(far)):
        t = unreal.AssetImportTask()
        for a, b in (('filename', os.path.join(ROOT, 'Textures', 'far', '%03d.png' % k)), ('destination_path', '/Game/Textures/Far2'), ('destination_name', 'F_%03d' % k), ('automated', True), ('save', False), ('replace_existing', True)): t.set_editor_property(a, b)
        tasks.append(t)
    A.import_asset_tasks(tasks); pics = [unreal.load_asset('/Game/Textures/Far2/F_%03d' % k) for k in range(len(far))]
    for q in pics: L.save_loaded_asset(q, False)
    arr = unreal.load_asset(stack) if L.does_asset_exist(stack) else A.create_asset('T_farStack2', '/Game/Textures', unreal.Texture2DArray, unreal.Texture2DArrayFactory()); say('stack', len(pics), unreal.BakuScatter.stack(arr, pics)); L.save_loaded_asset(arr, False)
say('textures', len(want))
# ---- parent materials (surfaces.py), then an instance per surface
SAVED = os.path.join(unreal.SystemLibrary.get_project_directory(), 'Saved', 'imported.json'); done = json.load(open(SAVED)) if os.path.exists(SAVED) else {}
if MODE == 'map':
    for q in sorted(os.listdir(os.path.dirname(SAVED))):
        if q.startswith('imported_'): done.update(json.load(open(os.path.join(os.path.dirname(SAVED), q)))); os.remove(os.path.join(os.path.dirname(SAVED), q))
if MODE == 'part':
    for q in sorted(os.listdir(os.path.dirname(SAVED))):
        if q.startswith('imported_'): done.update(json.load(open(os.path.join(os.path.dirname(SAVED), q))))
TO = SAVED.replace('.json', '_' + ARG[2] + '.json') if MODE == 'part' else SAVED
def mark(k, v): done[k] = v; open(TO, 'w').write(json.dumps(done))
def digest(*files):
    h = hashlib.md5()
    for f in files:
        with open(f, 'rb') as q:
            for b in iter(lambda: q.read(1 << 20), b''): h.update(b)
    return h.hexdigest()
stamp = digest(os.path.join(unreal.SystemLibrary.get_project_directory(), 'Scripts', 'surfaces.py'), os.path.join(ROOT, 'Data', 'materials.json')); fresh = done.get('surfaces') != stamp
parents = surfaces.build(tname, fresh and MODE != 'part'); inst = {}
for n in sorted(used):
    d = table[n]; p = '/Game/Materials/' + n.replace('M_', 'MI_', 1)
    if L.does_asset_exist(p) and (not fresh or MODE == 'part'): inst[n] = unreal.load_asset(p); continue
    i = unreal.load_asset(p) if L.does_asset_exist(p) else A.create_asset(os.path.basename(p), '/Game/Materials', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    kind = surfaces.kind(n, d); ME.set_material_instance_parent(i, parents[kind])
    if d['two'] and not d['cut']: o = i.get_editor_property('base_property_overrides'); o.set_editor_property('override_two_sided', True); o.set_editor_property('two_sided', True); i.set_editor_property('base_property_overrides', o)
    if d.get('base'): ME.set_material_instance_texture_parameter_value(i, 'Base', unreal.load_asset('/Game/Textures/' + tname(d['base'])))
    if d.get('bump'): ME.set_material_instance_texture_parameter_value(i, 'Bump', unreal.load_asset('/Game/Textures/' + tname(d['bump'])))
    b = [min(1.6, max(0, c)) ** 2.2 for c in d['brightness']]; ME.set_material_instance_vector_parameter_value(i, 'Color', unreal.LinearColor(b[0], b[1], b[2], 1))
    for k, val in (('ScaleU', d['scale'][0]), ('ScaleV', d['scale'][1]), ('Smooth', d['smooth']), ('Metal', d['metal']), ('SmoothFromPicture', 1 if d['alphaSmooth'] and not d['cut'] and d.get('base') else 0), ('UseTint', 1 if d['cells'] else 0), ('City', d.get('city', 0)), *([('Lamp', d['lamp'])] if d.get('lamp') else []), *([('Opacity', .62)] if kind == 'M_BakuPoly' else [])): ME.set_material_instance_scalar_parameter_value(i, k, float(val))
    if d['cells'] and kind == 'M_Baku': ME.set_material_instance_vector_parameter_value(i, 'Cells', unreal.LinearColor(*d['cells']))
    if d.get('flood') and kind in ('M_Baku', 'M_BakuLed'): ME.set_material_instance_scalar_parameter_value(i, 'Flood', float(d['flood']))
    if n in surfaces.LAMPS: ME.set_material_instance_scalar_parameter_value(i, 'Lamp', surfaces.LAMPS[n])
    ME.update_material_instance(i); L.save_loaded_asset(i, False); inst[n] = i
for n in inst: pass
say('surfaces', len(inst))
# ---- meshes: geometry only, our own materials by slot name
pipe = unreal.load_asset('/Interchange/Pipelines/DefaultGLTFAssetsPipeline'); pipe = unreal.new_object(pipe.get_class(), template=pipe) if False else L.duplicate_asset('/Interchange/Pipelines/DefaultGLTFAssetsPipeline', '/Game/Import/BakuPipeline') if not L.does_asset_exist('/Game/Import/BakuPipeline') else unreal.load_asset('/Game/Import/BakuPipeline')
def put(o, k, v):
    try: o.set_editor_property(k, v)
    except Exception as e: unreal.log_warning('BAKU setting %s: %s' % (k, str(e)[:160]))
mp = pipe.get_editor_property('material_pipeline'); put(mp, 'import_materials', False); put(mp.get_editor_property('texture_pipeline'), 'import_textures', False); me = pipe.get_editor_property('mesh_pipeline'); put(me, 'build_nanite', False); put(me, 'distance_field_resolution_scale', 0.6); put(me, 'use_full_precision_u_vs', True); put(me, 'generate_lightmap_u_vs', False); put(me, 'collision', False); L.save_loaded_asset(pipe, False)
light = '/Game/Import/BakuPipelineFine'
if not L.does_asset_exist(light): q = L.duplicate_asset('/Game/Import/BakuPipeline', light); put(q.get_editor_property('mesh_pipeline'), 'distance_field_resolution_scale', 0.0); L.save_loaded_asset(q, False)
mgr = unreal.InterchangeManager.get_interchange_manager_scripted()
if MODE == 'prep': mark('surfaces', stamp); say('DONE'); sys.exit(0)
def mesh(f, folder, nanite, far=None):
    n = os.path.splitext(os.path.basename(f))[0]; p = '/Game/%s/%s' % (folder, n)
    t1 = time.time()
    found = lambda: [a for a in L.list_assets('/Game/' + folder, True) if os.path.basename(a).split('.')[0] == n and isinstance(unreal.load_asset(a), unreal.StaticMesh)]
    r = found(); sig = digest(os.path.join(ROOT, f), os.path.join(ROOT, f[:-5] + '.bin'), *([os.path.join(ROOT, far[:-5] + '.bin')] if far else []))
    if not r or done.get(n) != sig or (far and unreal.load_asset(r[0]).get_num_lods() < 2):
        par = unreal.ImportAssetParameters(); par.set_editor_property('is_automated', True); par.set_editor_property('replace_existing', True); par.set_editor_property('override_pipelines', [unreal.SoftObjectPath('/Game/Import/BakuPipelineFine.BakuPipelineFine' if folder in ('Fine', 'Props', 'Cars', 'Far') else '/Game/Import/BakuPipeline.BakuPipeline')]); mgr.import_asset('/Game/' + folder, unreal.InterchangeManager.create_source_data(os.path.join(ROOT, f)), par); unreal.AssetRegistryHelpers.get_asset_registry(); r = found()
        if not r: unreal.log_error('BAKU mesh not imported: ' + f + ' folder has ' + str(L.list_assets('/Game/' + folder, True)[:5])); return None
        m = unreal.load_asset(r[0])
        names = [x['name'] for x in json.load(open(os.path.join(ROOT, f), encoding='utf-8'))['materials']]; slots = m.get_editor_property('static_materials')
        want = []
        for k in range(len(slots)):
            s = str(slots[k].get_editor_property('material_slot_name')); q = s if s in inst else names[k] if len(slots) == len(names) else None
            if not q: unreal.log_warning('BAKU slot %s of %s' % (s, n))
            want.append(inst[q] if q else None)
        if not unreal.BakuScatter.dress(m, want, nanite): unreal.log_error('BAKU not dressed ' + n)
        if far:
            q = mesh(far, 'Far', False)
            if not q or not unreal.BakuScatter.add_far(m, q, .42, inst['M_cityFar']): unreal.log_error('BAKU no far version ' + n)
        L.save_loaded_asset(m, False); mark(n, sig); say(n, 'slots', len(want), 'took %.1f s' % (time.time() - t1))
    m = unreal.load_asset(r[0])
    return m
if MODE == 'part':
    i, n = int(ARG[2]), int(ARG[3]); work = [(t['file'], 'Fine' if t.get('fine') else 'City', t.get('far')) for t in tiles] + [(l['file'], 'Landmarks') for l in marks] + [(p['mesh'], 'Props') for p in manifest['props'].values()] + [(k + c['id'] + '.gltf', 'Cars') for c in manifest.get('cars', []) for k in ('Car_', 'Wheel_')] + [('Room_' + r['name'] + '.gltf', 'Rooms') for r in manifest.get('rooms', [])]; work = work[i::n]; bad = 0
    for k, w in enumerate(work):
        if not mesh(w[0], w[1], False, w[2] if len(w) > 2 else None): bad += 1
        if k % 25 == 0: say('part', i, k, 'of', len(work)); unreal.SystemLibrary.collect_garbage()
    say('part', i, 'finished, failed', bad); say('DONE'); sys.exit(0)
LE = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); AE = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); MAP = '/Game/Maps/Baku'
if L.does_asset_exist(MAP) and not L.delete_asset(MAP): raise RuntimeError('old map could not be removed')
if not LE.new_level(MAP): raise RuntimeError('map not created')
V = lambda x, y, z: unreal.Vector(-x * 100, z * 100, y * 100); placed = 0
for k, t in enumerate(tiles + marks):
    city = k < len(tiles); fine = bool(t.get('fine')); where = 'Landmarks' if not city else 'Fine' if fine else 'City'; m = mesh(t['file'], where, False, t.get('far'))
    if not m: continue
    a = AE.spawn_actor_from_class(unreal.StaticMeshActor, V(*t['origin'])); a.static_mesh_component.set_static_mesh(m); a.set_actor_label(m.get_name()); a.set_folder_path(where); placed += 1
    if fine: a.static_mesh_component.set_editor_property('ld_max_draw_distance', 52000.0)
    if k == 0: b = m.get_bounding_box(); say('first tile', t['file'], 'box', b.min, b.max)
    if k % 40 == 0: say('placed', placed); unreal.SystemLibrary.collect_garbage()
say('meshes', placed)
for n, p in manifest['props'].items():
    m = mesh(p['mesh'], 'Props', False)
    if not m: continue
    lod = 'b' + digest(os.path.join(ROOT, p['mesh'][:-5] + '.bin'), os.path.join(ROOT, p['mesh'][:-5] + '_far.bin'))
    if not n.startswith('L_') and (m.get_num_lods() < 2 or done.get('lod_' + n) != lod):                  # a light version for far away
        far = mesh(p['mesh'].replace('.gltf', '_far.gltf'), 'Props', False)
        if far: ok = unreal.BakuScatter.add_far(m, far, .17 if n in ('broadleaf', 'pine', 'palm', 'cypress', 'eldar', 'olive') else .05); L.save_loaded_asset(m, False); mark('lod_' + n, lod); say(n, 'levels', m.get_num_lods(), ok)
    rows = []
    for r in csv.DictReader(open(os.path.join(ROOT, p['places']))):
        x, y, z = float(r['x']), float(r['y']), float(r['z'])
        if x0 < x < x1 and z0 < z < z1: rows.append(unreal.Transform(V(x, y, z), unreal.Rotator(0, 0, float(r['yaw_degrees'])), unreal.Vector(1, 1, 1) * float(r['scale'])))
    if rows and not WORLD: a = AE.spawn_actor_from_class(unreal.BakuScatter, unreal.Vector(0, 0, 0)); a.set_actor_label('Field_' + n); trees = n in ('broadleaf', 'pine', 'palm', 'cypress', 'eldar', 'olive'); a.fill(m, rows, 900 if trees else 260 if n.startswith('L_') else 600 if n in ('tank', 'tankBlue') else 400 if n in ('lamp', 'signal', 'shelter', 'flagpole', 'chandelier') else 160, not n.startswith('L_')); say(n, len(rows))
for r in manifest.get('rooms', []): mesh('Room_' + r['name'] + '.gltf', 'Rooms', False)
for c in manifest.get('cars', []):
    for k in ('Car_', 'Wheel_'): mesh(k + c['id'] + '.gltf', 'Cars', False)
# ---- sun, sky, haze, exposure, sea
sun = AE.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 30000), unreal.MathLibrary.make_rot_from_x(unreal.Vector(0.5547, 0.3775, -0.7415))); c = sun.get_component_by_class(unreal.DirectionalLightComponent); c.set_editor_property('intensity', 90000.0); c.set_editor_property('atmosphere_sun_light', True); c.set_mobility(unreal.ComponentMobility.MOVABLE)
AE.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)); cl = AE.spawn_actor_from_class(unreal.VolumetricCloud, unreal.Vector(0, 0, 0)).get_component_by_class(unreal.VolumetricCloudComponent)
for k, v in (('view_sample_count_scale', .35), ('reflection_view_sample_count_scale_value', .15), ('shadow_view_sample_count_scale', .3), ('shadow_reflection_view_sample_count_scale_value', .15)): cl.set_editor_property(k, v)
sl = AE.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 5000)).get_component_by_class(unreal.SkyLightComponent); sl.set_mobility(unreal.ComponentMobility.MOVABLE); sl.set_editor_property('real_time_capture', True)
fog = AE.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0)).get_component_by_class(unreal.ExponentialHeightFogComponent); fog.set_editor_property('fog_density', .012); fog.set_editor_property('fog_height_falloff', .035); fog.set_editor_property('start_distance', 25000.0); fog.set_editor_property('fog_max_opacity', .85); fog.set_editor_property('sky_atmosphere_ambient_contribution_color_scale', unreal.LinearColor(2.4, 2.3, 2.2, 1))
pp = AE.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0)); pp.set_editor_property('unbound', True); st = pp.get_editor_property('settings'); st.set_editor_property('override_auto_exposure_min_brightness', True); st.set_editor_property('override_auto_exposure_max_brightness', True); st.set_editor_property('override_auto_exposure_bias', True); st.set_editor_property('auto_exposure_bias', 0.15); st.set_editor_property('override_vignette_intensity', True); st.set_editor_property('vignette_intensity', .12); st.set_editor_property('override_motion_blur_amount', True); st.set_editor_property('motion_blur_amount', .12); st.set_editor_property('auto_exposure_min_brightness', 12.0); st.set_editor_property('auto_exposure_max_brightness', 15.0); pp.set_editor_property('settings', st)
p = AE.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0)); p.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane')); p.set_actor_scale3d(unreal.Vector(70000, 70000, 1)); p.set_actor_label('Sea'); p.static_mesh_component.set_material(0, parents['M_BakuSea']); p.set_actor_enable_collision(False)
AE.spawn_actor_from_class(unreal.PlayerStart, V(-80, 60, -2362), unreal.MathLibrary.make_rot_from_x(unreal.Vector(15, -6, 0))); ok = LE.save_current_level(); L.save_directory('/Game', True, True)
mark('surfaces', stamp)
size = os.path.getsize(os.path.join(unreal.SystemLibrary.get_project_directory(), 'Content', 'Maps', 'Baku.umap'))
if not ok or size < 10000: raise RuntimeError('map not saved properly: %s, %d bytes' % (ok, size))
say('actors', len(AE.get_all_level_actors()), 'map bytes', size); say('DONE')
