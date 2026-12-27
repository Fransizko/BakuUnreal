# Şəhər avtobusları (Generator/Tools/buses) /Game/Autos qovluğuna: import_bus.py
import unreal, os
BAKU = os.path.dirname(os.path.normpath(os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())))).replace('\\', '/')
TO = '/Game/Autos/'; L = unreal.EditorAssetLibrary; A = unreal.AssetToolsHelpers.get_asset_tools(); ME = unreal.MaterialEditingLibrary
look = {'A_solid': TO + 'M_AutoSolid', 'A_glass': TO + 'M_AutoGlass', 'A_clear': TO + 'M_AutoGlassClear', 'A_tail': TO + 'M_AutoTail', 'A_headglow': TO + 'M/MI_headglow', 'A_tailglow': TO + 'M/MI_tailglow', 'A_led0': TO + 'M_MetroBoard', 'A_led1': TO + 'M_MetroBoard'}
look = {k: unreal.load_asset(v) for k, v in look.items()}
for file, name in (('bakubus', 'Bus_bakubus'), ('faiqoglu', 'Bus_faiqoglu'), ('sade', 'Bus_plain')):
    t = unreal.AssetImportTask()
    for a, b in (('filename', BAKU + '/Generator/Tools/buses/out/' + file + '.png'), ('destination_path', TO + 'T'), ('destination_name', 'T_bus_' + file), ('automated', True), ('replace_existing', True), ('save', False)): t.set_editor_property(a, b)
    A.import_asset_tasks([t]); x = unreal.load_asset(TO + 'T/T_bus_' + file); x.set_editor_property('max_texture_size', 4096); x.set_editor_property('srgb', True); L.save_loaded_asset(x, False)
    p = TO + 'M/MI_bus_' + file; i = unreal.load_asset(p) if L.does_asset_exist(p) else A.create_asset('MI_bus_' + file, TO + 'M', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); ME.set_material_instance_parent(i, unreal.load_asset(TO + 'M_AutoPic')); ME.set_material_instance_texture_parameter_value(i, 'Base', x); ME.set_material_instance_scalar_parameter_value(i, 'Rough', .2); ME.set_material_instance_scalar_parameter_value(i, 'Paint', 0.); ME.update_material_instance(i); L.save_loaded_asset(i, False)
    look['A_bus'] = i; far = BAKU + '/Export/Cars/' + name + '_far.gltf'; ok = unreal.BakuMaker.make(BAKU + '/Export/Cars/' + name + '.gltf', far if os.path.exists(far) else '', TO + name, look, False); unreal.log('BAKU bus %s %s' % (name, ok))
unreal.log('BAKU BUSES DONE')
