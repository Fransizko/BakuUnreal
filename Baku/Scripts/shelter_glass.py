# Clear glass for the bus stop instead of the black car glass: try.ps1 -s shelter_glass.py
import unreal
L = unreal.EditorAssetLibrary; ME = unreal.MaterialEditingLibrary; path = '/Game/Materials/M_BakuClearGlass'
if not L.does_asset_exist(path):
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_BakuClearGlass', '/Game/Materials', unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('two_sided', True); m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING); m.set_editor_property('used_with_instanced_static_meshes', True)
    def value(p, v, y, colour=False):
        c = ME.create_material_expression(m, unreal.MaterialExpressionConstant3Vector if colour else unreal.MaterialExpressionConstant, -400, y); c.set_editor_property('constant' if colour else 'r', v); ME.connect_material_property(c, '', p)
    value(unreal.MaterialProperty.MP_BASE_COLOR, unreal.LinearColor(.28, .36, .36), 0, True); value(unreal.MaterialProperty.MP_ROUGHNESS, .06, 200); value(unreal.MaterialProperty.MP_SPECULAR, .5, 300); value(unreal.MaterialProperty.MP_OPACITY, .22, 400)
    ME.recompile_material(m); L.save_loaded_asset(m, False)
glass = unreal.load_asset(path)
for n in ('Prop_shelter', 'Prop_shelter_far'):
    m = unreal.load_asset('/Game/Props/%s/StaticMeshes/%s' % (n, n)); s = m.get_editor_property('static_materials'); want = []
    for q in s: k = str(q.get_editor_property('material_slot_name')); want.append(glass if 'glass' in k else q.get_editor_property('material_interface'))
    ok = unreal.BakuScatter.dress(m, want, False); L.save_loaded_asset(m, False); unreal.log('BAKU %s %s %s' % (n, ok, [w.get_name() if w else None for w in want]))
m = unreal.load_asset('/Game/Props/Prop_shelter/StaticMeshes/Prop_shelter'); q = unreal.load_asset('/Game/Props/Prop_shelter_far/StaticMeshes/Prop_shelter_far'); unreal.log('BAKU far %s levels %d' % (unreal.BakuScatter.add_far(m, q, .05), m.get_num_lods())); L.save_loaded_asset(m, False); unreal.log('BAKU DONE')
