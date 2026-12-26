# The city buses (busmodel.js) into /Game/Autos: import_bus.py
import unreal, os
BAKU = os.path.dirname(os.path.normpath(os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())))).replace('\\', '/')   # project folder
TO = '/Game/Autos/'; look = {'A_solid': TO + 'M_AutoSolid', 'A_glass': TO + 'M_AutoGlass', 'A_tail': TO + 'M_AutoTail', 'A_headglow': TO + 'M/MI_headglow', 'A_tailglow': TO + 'M/MI_tailglow', 'A_led0': TO + 'M_MetroBoard', 'A_led1': TO + 'M_MetroBoard'}
look = {k: unreal.load_asset(v) for k, v in look.items()}
for n in ('Bus_bakubus', 'Bus_faiqoglu', 'Bus_plain'):
    ok = unreal.BakuMaker.make(BAKU + '/Export/Cars/' + n + '.gltf', '', TO + n, look, False); unreal.log('BAKU bus %s %s' % (n, ok))
# the metro train in the violet of Baku
A = unreal.AssetToolsHelpers.get_asset_tools()
for n in ('metro_0', 'metro_6', 'metro_12'):
    t = unreal.AssetImportTask(); t.set_editor_property('filename', BAKU + '/Generator/Tools/data/cars/tex/baku/' + n + '.png'); t.set_editor_property('destination_path', TO + 'T'); t.set_editor_property('destination_name', 'T_' + n); t.set_editor_property('automated', True); t.set_editor_property('replace_existing', True); t.set_editor_property('save', False); A.import_asset_tasks([t]); x = unreal.load_asset(TO + 'T/T_' + n); x.set_editor_property('max_texture_size', 2048); ok = unreal.EditorAssetLibrary.save_loaded_asset(x, False); unreal.log('BAKU train picture %s %s' % (n, ok))
unreal.log('BAKU DONE')
