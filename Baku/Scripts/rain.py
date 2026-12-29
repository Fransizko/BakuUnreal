# Weather after the rain: the painted skies (Export/Textures/skyRain.exr, skyRainDusk.exr), the dome that shows them and the wet surfaces.  try.ps1 -s rain.py -more "sky wet"
import unreal, os, sys, json, hashlib, importlib
P = unreal.SystemLibrary.get_project_directory(); ROOT = os.path.normpath(os.path.join(P, '..', 'Export')); sys.path.insert(0, os.path.join(P, 'Scripts')); import surfaces; importlib.reload(surfaces)
L = unreal.EditorAssetLibrary; ME = unreal.MaterialEditingLibrary; A = unreal.AssetToolsHelpers.get_asset_tools(); MP = unreal.MaterialProperty; ARG = sys.argv[1:]
air = surfaces.air()
if 'sky' in ARG:
    pics = {}
    for f, n in (('skyRain.exr', 'T_skyRain'), ('skyRainDusk.exr', 'T_skyRainDusk')):
        t = unreal.AssetImportTask()
        for k, v in (('filename', os.path.join(ROOT, 'Textures', f)), ('destination_path', '/Game/Textures'), ('destination_name', n), ('automated', True), ('save', False), ('replace_existing', True)): t.set_editor_property(k, v)
        A.import_asset_tasks([t]); x = unreal.load_asset('/Game/Textures/' + n)
        for k, v in (('srgb', False), ('compression_settings', unreal.TextureCompressionSettings.TC_HDR_COMPRESSED), ('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS), ('address_x', unreal.TextureAddress.TA_WRAP), ('address_y', unreal.TextureAddress.TA_CLAMP), ('never_stream', True)): x.set_editor_property(k, v)
        L.save_loaded_asset(x, False); pics[n] = x; unreal.log('BAKU sky picture %s %dx%d' % (n, x.blueprint_get_size_x(), x.blueprint_get_size_y()))
    p = '/Game/Materials/M_BakuDome'; m = unreal.load_asset(p) if L.does_asset_exist(p) else A.create_asset('M_BakuDome', '/Game/Materials', unreal.Material, unreal.MaterialFactoryNew()); ME.delete_all_material_expressions(m)
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True); m.set_editor_property('is_sky', True)
    c = ME.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0); ins = []; put = []
    def add(k, e, pin=''): i = unreal.CustomInput(); i.set_editor_property('input_name', k); ins.append(i); put.append((k, e, pin))
    add('V', ME.create_material_expression(m, unreal.MaterialExpressionCameraVectorWS, -800, 0))
    for k, n in (('Day', 'T_skyRain'), ('Dusk', 'T_skyRainDusk')): e = ME.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter, -800, 100); e.set_editor_property('parameter_name', k); e.set_editor_property('texture', pics[n]); e.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR); add(k, e)
    for k in ('Evening', 'Light', 'Town', 'Turn'): e = ME.create_material_expression(m, unreal.MaterialExpressionCollectionParameter, -800, 300); e.set_editor_property('collection', air); e.set_editor_property('parameter_name', k); add(k, e)
    c.set_editor_property('inputs', ins); c.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3); c.set_editor_property('code', '''float3 d=normalize(float3(V.x,-V.z,-V.y)); float2 uv=float2(atan2(d.x,d.z)/6.2831853+Turn,1-sqrt(saturate(asin(clamp(d.y,0,1))/1.5707963))); uv.y=min(uv.y,.9995);
float3 a=Evening<.999?Texture2DSampleLevel(Day,DaySampler,uv,0).rgb:0,b=Evening>.001?Texture2DSampleLevel(Dusk,DuskSampler,uv,0).rgb:0; float3 c=lerp(a,b,Evening)*Light;
c+=Town*float3(1,.62,.34)*(.25+.75*exp(-max(d.y,0)*3.2))*(.55+.9*dot(b+a,float3(.3,.5,.2))); return d.y<0?c*lerp(1,.35,saturate(-d.y*6)):c;''')
    for k, e, pin in put:
        if not ME.connect_material_expressions(e, pin, c, k): unreal.log_error('BAKU dome: %s not connected' % k)
    ME.connect_material_property(c, '', MP.MP_EMISSIVE_COLOR); ME.recompile_material(m); L.save_loaded_asset(m, False); unreal.log('BAKU dome made')
if 'wet' in ARG:
    tname = lambda f: 'T_' + ''.join(c if c.isalnum() or c == '_' else '_' for c in os.path.splitext(f)[0])
    lost = [f for f in ('ground.png', 'bakuSatellite.png', 'bakuSkySat.jpg', 'leafy_grass_Diffuse.jpg', 'leafy_grass_nor_gl.jpg', 'concrete_pavement_Diffuse.jpg', 'concrete_pavement_nor_gl.jpg', 'clean_asphalt_Diffuse.jpg', 'clean_asphalt_nor_gl.jpg') if not L.does_asset_exist('/Game/Textures/' + tname(f))]
    if lost: unreal.log_error('BAKU pictures not found: %s' % lost); sys.exit(3)
    only = [a for a in ARG if a.startswith('M_')]; surfaces.build(tname, set(only) or set(surfaces.SOAK))
    for n, k, v in (('MI_marking', 'Worn', 1), ('MI_marking', 'Soak', 1), ('MI_kerb', 'Soak', .25), ('MI_roof', 'Soak', .5)):
        i = unreal.load_asset('/Game/Materials/' + n)
        if i: ME.set_material_instance_scalar_parameter_value(i, k, v); ME.update_material_instance(i); L.save_loaded_asset(i, False)
    unreal.log('BAKU wet surfaces ' + ' '.join(sorted(only or surfaces.SOAK)))
unreal.log('BAKU DONE')
