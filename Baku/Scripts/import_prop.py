# One or more small things into the project again, with the materials they already have: try.ps1 -s import_prop.py -more "shelter bench"
import unreal, os, sys, json
P = unreal.SystemLibrary.get_project_directory(); E = os.path.normpath(os.path.join(P, '..', 'Export')); L = unreal.EditorAssetLibrary; mgr = unreal.InterchangeManager.get_interchange_manager_scripted()
slots = lambda m: {str(s.get_editor_property('material_slot_name')): s.get_editor_property('material_interface') for s in m.get_editor_property('static_materials')}
def bring(n):
    to = '/Game/Props/%s/StaticMeshes/%s' % (n, n); old = unreal.load_asset(to); f = os.path.join(E, n + '.gltf')
    if not old or not os.path.exists(f): unreal.log_error('BAKU no ' + n); return None, 0
    was = slots(old); lods = old.get_num_lods(); par = unreal.ImportAssetParameters()
    for a, b in (('is_automated', True), ('replace_existing', True), ('override_pipelines', [unreal.SoftObjectPath('/Game/Import/BakuPipelineFine.BakuPipelineFine')])): par.set_editor_property(a, b)
    mgr.import_asset('/Game/Props', unreal.InterchangeManager.create_source_data(f), par); m = unreal.load_asset(to); names = [x['name'] for x in json.load(open(f, encoding='utf-8'))['materials']]
    now = [str(s.get_editor_property('material_slot_name')) for s in m.get_editor_property('static_materials')]; want = [was.get(s if s in names else names[0]) for s in now]   # a slot the new model no longer uses takes a plain material
    if None in want: unreal.log_error('BAKU %s: slots %s, before %s' % (n, now, list(was))); return None, 0
    if not unreal.BakuScatter.dress(m, want, False): unreal.log_error('BAKU not dressed ' + n)
    unreal.log('BAKU %s slots %s lods %d -> %d, triangles %d' % (n, now, lods, m.get_num_lods(), m.get_num_triangles(0))); return m, lods
for n in sys.argv[1:]:
    m, lods = bring('Prop_' + n); q, _ = bring('Prop_' + n + '_far') if m else (None, 0)
    if m and q and lods > 1: unreal.log('BAKU %s far version %s, levels %d' % (n, unreal.BakuScatter.add_far(m, q, .17 if n in ('broadleaf', 'pine', 'palm', 'cypress', 'eldar', 'olive') else .05), m.get_num_lods()))
    for a in (m, q):
        if a: L.save_loaded_asset(a, False)
unreal.log('BAKU DONE')
