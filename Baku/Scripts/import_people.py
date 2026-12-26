# People: Microsoft Rocketbox models (MIT licence) with idle, walk and run. One skeleton for everybody.
import unreal, os, json, math
G = os.path.normpath(os.path.join(unreal.SystemLibrary.get_project_directory(), '..', 'Generator', 'Assets', 'Baku', 'People')); L = unreal.EditorAssetLibrary; ME = unreal.MaterialEditingLibrary; A = unreal.AssetToolsHelpers.get_asset_tools()
def say(*a): unreal.log('BAKU ' + ' '.join(str(x) for x in a))
def put(o, k, v):
    try: o.set_editor_property(k, v)
    except Exception as e: unreal.log_warning('BAKU setting %s: %s' % (k, str(e)[:200]))
mgr = unreal.InterchangeManager.get_interchange_manager_scripted(); PIPE = '/Game/People/Pipe'
def pipeline(anim, skeleton):
    name = 'PipeMove' if anim else 'PipeBody'; p = unreal.load_asset('/Game/People/' + name) if L.does_asset_exist('/Game/People/' + name) else A.duplicate_asset(name, '/Game/People', unreal.load_asset('/Interchange/Pipelines/DefaultFBXOBJAssetsPipeline')); m = p.get_editor_property('material_pipeline'); put(m, 'import_materials', False); put(m.get_editor_property('texture_pipeline'), 'import_textures', False)
    me = p.get_editor_property('mesh_pipeline'); put(me, 'import_static_meshes', False); put(me, 'import_skeletal_meshes', not anim); put(me, 'create_physics_asset', False); put(me, 'import_morph_targets', False)
    an = p.get_editor_property('animation_pipeline'); put(an, 'import_animations', anim); c = p.get_editor_property('common_skeletal_meshes_and_animations_properties'); put(c, 'import_only_animations', anim)
    if skeleton: put(c, 'skeleton', skeleton)
    L.save_loaded_asset(p, False); return '/Game/People/%s.%s' % (name, name)
def bring(f, to, anim, skeleton):
    use = pipeline(anim, skeleton); par = unreal.ImportAssetParameters(); par.set_editor_property('is_automated', True); par.set_editor_property('replace_existing', True); par.set_editor_property('override_pipelines', [unreal.SoftObjectPath(use)]); r = mgr.import_asset(to, unreal.InterchangeManager.create_source_data(f), par)
    return [unreal.load_asset(a) for a in L.list_assets(to, True)]
names = sorted(d for d in os.listdir(G) if '_Adult_' in d and os.path.isdir(os.path.join(G, d))); skeleton = None; out = {'people': [], 'moves': {}}
for n in names:
    to = '/Game/People/' + n; have = [unreal.load_asset(a) for a in L.list_assets(to, True)] if L.does_directory_exist(to) else []
    mesh = next((a for a in have if isinstance(a, unreal.SkeletalMesh)), None)
    if not mesh: have = bring(os.path.join(G, n, n + '.fbx'), to, False, skeleton); mesh = next((a for a in have if isinstance(a, unreal.SkeletalMesh)), None)
    if not mesh: unreal.log_error('BAKU no person ' + n); continue
    skeleton = skeleton or mesh.get_editor_property('skeleton'); tex = {}
    tasks = []
    for f in os.listdir(os.path.join(G, n)):
        if not f.lower().endswith('.png'): continue
        k = 'T_' + n + '_' + f[:-4]; tex[f[:-4].split('_', 1)[1]] = '/Game/People/Textures/' + k
        if L.does_asset_exist('/Game/People/Textures/' + k): continue
        t = unreal.AssetImportTask()
        for a, b in (('filename', os.path.join(G, n, f)), ('destination_path', '/Game/People/Textures'), ('destination_name', k), ('automated', True), ('save', False), ('replace_existing', True)): t.set_editor_property(a, b)
        tasks.append(t)
    A.import_asset_tasks(tasks)
    for t in tasks:
        a = unreal.load_asset('/Game/People/Textures/' + t.get_editor_property('destination_name'))
        if not a: unreal.log_error('BAKU picture not read ' + t.get_editor_property('filename')); continue
        a.set_editor_property('max_texture_size', 1024)
        if 'normal' in a.get_name(): a.set_editor_property('srgb', False); a.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP); a.set_editor_property('flip_green_channel', True)
        L.save_loaded_asset(a, False)
    mats = mesh.get_editor_property('materials'); line = []
    for i, s in enumerate(mats):
        slot = str(s.get_editor_property('material_slot_name')).lower(); part = 'opacity' if 'opac' in slot else 'head' if 'head' in slot else 'body'; p = '/Game/People/Materials/MI_%s_%s' % (n, part)
        mi = unreal.load_asset(p) if L.does_asset_exist(p) else A.create_asset(os.path.basename(p), '/Game/People/Materials', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        ME.set_material_instance_parent(mi, unreal.load_asset('/Game/Materials/M_BakuHair' if part == 'opacity' else '/Game/Materials/M_BakuPerson'))
        if tex.get(part + '_color'): ME.set_material_instance_texture_parameter_value(mi, 'Base', unreal.load_asset(tex[part + '_color']))
        if part != 'opacity' and tex.get(part + '_normal'): ME.set_material_instance_texture_parameter_value(mi, 'Bump', unreal.load_asset(tex[part + '_normal']))
        ME.update_material_instance(mi); L.save_loaded_asset(mi, False); s.set_editor_property('material_interface', mi); mats[i] = s; line.append(slot + '>' + part)
    mesh.set_editor_property('materials', mats); L.save_loaded_asset(mesh, False); b = mesh.get_bounds(); out['people'].append({'name': n, 'path': mesh.get_path_name(), 'female': n.startswith('Female')}); say(n, 'height %.0f' % (b.box_extent.z * 2), 'extent', b.box_extent, 'materials', line)
O = unreal.AnimPoseEvaluationOptions()
for f in sorted(os.listdir(os.path.join(G, 'anim'))):
    if not f.lower().endswith('.fbx'): continue
    k = f.split('.')[0]; to = '/Game/People/Moves/' + k; have = [unreal.load_asset(a) for a in L.list_assets(to, True)] if L.does_directory_exist(to) else []; s = next((a for a in have if isinstance(a, unreal.AnimSequence)), None)
    if not s: have = bring(os.path.join(G, 'anim', f), to, True, skeleton); s = next((a for a in have if isinstance(a, unreal.AnimSequence)), None)
    if not s: unreal.log_error('BAKU no move ' + k); continue
    n = s.get_play_length(); E = unreal.AnimPoseExtensions; bones = [str(b) for b in E.get_bone_names(E.get_anim_pose_at_time(s, 0, O))][:4]; at = lambda t, b: E.get_bone_pose(E.get_anim_pose_at_time(s, t, O), b, unreal.AnimPoseSpaces.WORLD).translation
    d = {b: at(n, b) - at(0, b) for b in bones}; v = max(d.values(), key=lambda q: math.hypot(q.x, q.y)); out['moves'][k] = {'path': s.get_path_name(), 'length': n, 'travel': math.hypot(v.x, v.y), 'dx': v.x, 'dy': v.y}; say(k, 'length %.2f' % n, {b: '%.0f %.0f %.0f' % (q.x, q.y, q.z) for b, q in d.items()})
json.dump(out, open(os.path.join(unreal.SystemLibrary.get_project_directory(), 'Content', 'BakuData', 'people.json'), 'w'), indent=1); L.save_directory('/Game/People', True, True); say('people', len(out['people']), 'moves', len(out['moves'])); say('DONE')
