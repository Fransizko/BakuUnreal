import unreal, time, json, os
BAKU = os.path.dirname(os.path.normpath(os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())))).replace('\\', '/')   # project folder
L = unreal.EditorAssetLibrary
for n in ('City_0_1', 'City_m1_m11'):
    old = [a for a in L.list_assets('/Game/City', True) if a.split('/')[-1].split('.')[0] == n]; m = unreal.load_asset(old[0]); unreal.log('BAKU old %s %s' % (n, unreal.BakuMaker.look(m)))
    s = {str(x.get_editor_property('material_slot_name')): x.get_editor_property('material_interface') for x in m.get_editor_property('static_materials')}
    t = time.time(); k = unreal.BakuMaker.make(BAKU + '/Export/%s.gltf' % n, BAKU + '/Export/%s_far.gltf' % n, '/Game/Try/' + n, s, True); unreal.log('BAKU made %d in %.2f s' % (k, time.time() - t)); unreal.log('BAKU new %s %s' % (n, unreal.BakuMaker.look(unreal.load_asset('/Game/Try/' + n))))
