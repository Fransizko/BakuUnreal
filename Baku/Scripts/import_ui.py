# Pictures of the screen (Generator/Tools/ui_art.ps1, map_ui.js) into the project: try.ps1 -s import_ui.py
import unreal, os
P = unreal.SystemLibrary.get_project_directory(); E = os.path.normpath(os.path.join(P, '..', 'Export')); A = unreal.AssetToolsHelpers.get_asset_tools(); L = unreal.EditorAssetLibrary
def bring(f, to, ui):
    t = unreal.AssetImportTask()
    for a, b in (('filename', f), ('destination_path', os.path.dirname(to)), ('destination_name', os.path.basename(to)), ('automated', True), ('save', False), ('replace_existing', True)): t.set_editor_property(a, b)
    A.import_asset_tasks([t]); x = unreal.load_asset(to)
    if not x: unreal.log_error('BAKU no picture ' + f); return
    x.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON if ui else unreal.TextureCompressionSettings.TC_DEFAULT); x.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI if ui else unreal.TextureGroup.TEXTUREGROUP_WORLD); x.set_editor_property('never_stream', ui)
    if ui: x.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE); x.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP); x.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP)
    L.save_loaded_asset(x, False); unreal.log('BAKU picture %s %d x %d' % (to, x.blueprint_get_size_x(), x.blueprint_get_size_y()))
for n in sorted(os.listdir(os.path.join(E, 'UI'))): bring(os.path.join(E, 'UI', n), '/Game/Textures/UI/' + n[:-4], True)
bring(os.path.join(E, 'Textures', 'mapUi.png'), '/Game/Textures/T_mapUi', False); unreal.log('BAKU DONE')
