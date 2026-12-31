"""Water of the Caspian: M_BakuWater for ABakuSea (BakuSea.cpp). Run by the editor without a window: sea.py [test out.png]
Waves lift the surface, shallow water lets the sand through, foam runs up the beaches. The distance to the shore comes from T_seaFull (Generator/Tools/sea_full.js)."""
import unreal, json, os, sys
P = unreal.SystemLibrary.get_project_directory(); L = unreal.EditorAssetLibrary; ME = unreal.MaterialEditingLibrary; A = unreal.AssetToolsHelpers.get_asset_tools(); MP = unreal.MaterialProperty; OT = unreal.CustomMaterialOutputType
EXT = json.load(open(os.path.join(P, 'Content', 'BakuData', 'extent.json')))
# ---- the map of distances
pic = os.path.normpath(os.path.join(P, '..', 'Export', 'Textures', 'seaFull.png')); t = unreal.AssetImportTask()
for k, v in (('filename', pic), ('destination_path', '/Game/Textures'), ('destination_name', 'T_seaFull'), ('automated', True), ('save', False), ('replace_existing', True)): t.set_editor_property(k, v)
A.import_asset_tasks([t]); T = unreal.load_asset('/Game/Textures/T_seaFull')
for k, v in (('srgb', False), ('compression_settings', unreal.TextureCompressionSettings.TC_BC7), ('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS), ('address_x', unreal.TextureAddress.TA_CLAMP), ('address_y', unreal.TextureAddress.TA_CLAMP), ('never_stream', True)): T.set_editor_property(k, v)
L.save_loaded_asset(T, False)
# ---- shared by both stages. p: game metres (x east, z north); far: metres from the camera
COMMON = '''struct F {
 float N(float2 p){float2 i=floor(p),q=frac(p);q=q*q*(3-2*q);float2 e=float2(127.1,311.7);float4 h=frac(sin(float4(dot(i,e),dot(i+float2(1,0),e),dot(i+float2(0,1),e),dot(i+1,e)))*43758.5);return lerp(lerp(h.x,h.y,q.x),lerp(h.z,h.w,q.x),q.y);}
 // height and slope of the open water: the long swell comes from the north, with the Khazri wind
 float3 Swell(float2 p,float t,float far,float amp,float cut){ float2 d[7]; d[0]=float2(.17,-.985); d[1]=float2(-.31,-.95); d[2]=float2(.52,-.85); d[3]=float2(-.7,-.71); d[4]=float2(.88,-.47); d[5]=float2(-.12,-.99); d[6]=float2(.36,.93); float len[7]={47,29,18,11,6.7,4.1,2.6}, a[7]={.17,.12,.085,.055,.034,.02,.011}; float3 r=0;
  for(int i=0;i<7;i++){ float k=6.2832/len[i], fade=saturate(2-far*cut/len[i])*lerp(1,amp,i<3?1:.55); float ph=dot(p,d[i])*k-t*sqrt(9.8*k)+i*2.3; float s,c; sincos(ph,s,c); float e=exp(s-1); r+=float3(e*1.6-.75,e*c*k*1.6*d[i])*a[i]*fade; } return r; }
 float2 Ripple(float2 p){ const float e=.23; return float2(N(p+float2(e,0))-N(p-float2(e,0)),N(p+float2(0,e))-N(p-float2(0,e)))/(2*e); }
 // lines of surf that roll towards a beach. x: height, y: foam
 float2 Surf(float2 p,float t,float s){ float n=N(p/38)*1.7+N(p/11)*.35, u=s/17+t*.13+n, c=frac(u), env=smoothstep(62,20,s)*smoothstep(-1,7,s), h=exp(-pow((c-.42)/.085,2))*.34*env, w=smoothstep(.37,.45,c)*(1-smoothstep(.45,.93,c)); return float2(h,w*env); }
} f;
float3 w=float3(-W.x,W.z,W.y)/100; float2 uv=(w.xz-float2(X0,Z0))/float2(SX,SZ); float4 m=any(uv<0)||any(uv>1)?float4(1,0,0,1):Texture2DSampleLevel(Map,MapSampler,float2(uv.x,1-uv.y),0);
float shore=m.r*m.r*512, beach=m.g, calm=saturate(m.b*1.6), far=length(W-Eye)/100, amp=lerp(1,.3,calm)*lerp(.3,1,smoothstep(8,220,shore));
'''.replace('X0', '%.1f' % EXT['x0']).replace('Z0', '%.1f' % EXT['z0']).replace('SX', '%.1f' % (EXT['x1'] - EXT['x0'])).replace('SZ', '%.1f' % (EXT['z1'] - EXT['z0']))
LIFT = COMMON + '''float3 g=f.Swell(w.xz,T,far,amp,.27); float y=g.x; if(beach>.05&&far<700){ y+=f.Surf(w.xz,T,shore).x*beach; y+=beach*.13*sin(T*.62+f.N(w.xz/26)*7)*smoothstep(26,4,shore); } return float3(0,0,y*100-900*smoothstep(.9,.45,m.a)); /* alpha 0: a foot tunnel lies here, the water goes down */'''
LOOK = COMMON + '''float3 g=f.Swell(w.xz,T,far,amp,.02); float2 sl=g.yz; float near=saturate(1-far/260);
float2 q1=float2(w.x*.8+w.z*.6,w.z*.8-w.x*.6), q2=float2(w.x*.55-w.z*.83,w.z*.55+w.x*.83); float2 r=f.Ripple(q1*.62+float2(T*.31,T*.22))*.075*saturate(1-far/420)+f.Ripple(q2*1.55-float2(T*.42,T*.51))*.06*near+f.Ripple(q1*3.7+float2(-T*.9,T*.8))*.035*saturate(1-far/90); sl+=r*lerp(1,.6,calm);
float2 sf=beach>.05&&far<900?f.Surf(w.xz,T,shore)*beach:0; float lace=f.N(w.xz*1.5+T*.12)*.55+f.N(w.xz*4.3-T*.2)*.45, foam=saturate(sf.y*1.5-(1-lace)*.85);
float edge=beach*smoothstep(4.2,.4,shore+(lace-.5)*3-sin(T*.62+f.N(w.xz/26)*7)*1.3); foam=max(foam,edge*saturate(lace*1.7-.35)); foam=max(foam,(1-beach)*smoothstep(1.6,.2,shore+lace)*.5);
float crest=smoothstep(.17,.30,length(g.yz)*lerp(1.5,1,amp))*saturate(f.N(w.xz*.9+T*.3)*1.8-.75)*saturate(1-far/900)*amp; foam=saturate(max(foam,crest*.8));
Nrm=normalize(float3(sl.x,-sl.y,1)); float patch=f.N(w.xz/170+T*.006)*.6+f.N(w.xz/43)*.4, deep=smoothstep(25,340,shore);
// per metre: what the water takes away and what it throws back
float3 take=lerp(float3(.46,.085,.10),float3(.62,.17,.155),deep), back=lerp(float3(.010,.047,.043),float3(.006,.037,.048),deep)*lerp(.75,1.25,patch); float town=max(calm,(1-beach)*.75)*(1-deep*.5); back=lerp(back,float3(.009,.024,.024),town); take=lerp(take,float3(.80,.27,.27),town);
float mud=beach*smoothstep(26,2,shore); back+=float3(.075,.062,.036)*mud; take+=float3(.02,.05,.12)*mud;
Take=take/100; Back=back/100; Cover=foam*.92; return float4(lerp(float3(.02,.05,.05),float3(.80,.84,.84),foam),lerp(lerp(.055,.16,saturate(far/2500)),.62,foam));'''
name = 'M_BakuWater'; path = '/Game/Materials/' + name; old = unreal.load_asset(path) if L.does_asset_exist(path) else None
if old: ME.delete_all_material_expressions(old)
m = old or A.create_asset(name, '/Game/Materials', unreal.Material, unreal.MaterialFactoryNew()); row = [0]
def E(c, x=-1200): row[0] += 1; return ME.create_material_expression(m, c, x, row[0] * 130 - 900)
tex = E(unreal.MaterialExpressionTextureObjectParameter); tex.set_editor_property('parameter_name', 'Map'); tex.set_editor_property('texture', T); tex.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
def custom(code, kind, outs, x, before):
    c = E(unreal.MaterialExpressionCustom, x); ins = []; W = E(unreal.MaterialExpressionWorldPosition); 
    if before: W.set_editor_property('world_position_shader_offset', unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    for k in ('W', 'T', 'Eye', 'Map'): i = unreal.CustomInput(); i.set_editor_property('input_name', k); ins.append(i)
    oo = []
    for k, n in outs: o = unreal.CustomOutput(); o.set_editor_property('output_name', k); o.set_editor_property('output_type', OT.CMOT_FLOAT1 if n == 1 else OT.CMOT_FLOAT3); oo.append(o)
    c.set_editor_property('output_type', kind); c.set_editor_property('inputs', ins); c.set_editor_property('additional_outputs', oo); c.set_editor_property('code', code)
    for k, e in (('W', W), ('T', E(unreal.MaterialExpressionTime)), ('Eye', E(unreal.MaterialExpressionCameraPositionWS)), ('Map', tex)):
        if not ME.connect_material_expressions(e, '', c, k): unreal.log_error('BAKU water: input ' + k)
    return c
lift = custom(LIFT, OT.CMOT_FLOAT3, [], -700, True); ok = ME.connect_material_property(lift, '', MP.MP_WORLD_POSITION_OFFSET)
look = custom(LOOK, OT.CMOT_FLOAT4, [('Nrm', 3), ('Take', 3), ('Back', 3), ('Cover', 1)], -700, True)
def mask(**ch): x = ME.create_material_expression(m, unreal.MaterialExpressionComponentMask, -400, row[0] * 130 - 900); row[0] += 1; [x.set_editor_property(q, q in ch) for q in 'rgba']; ME.connect_material_expressions(look, 'return', x, '') or ME.connect_material_expressions(look, '', x, ''); return x
ok &= ME.connect_material_property(mask(r=1, g=1, b=1), '', MP.MP_BASE_COLOR); ok &= ME.connect_material_property(mask(a=1), '', MP.MP_ROUGHNESS); ok &= ME.connect_material_property(look, 'Nrm', MP.MP_NORMAL)
m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER); m.set_editor_property('tangent_space_normal', False); m.set_editor_property('two_sided', False)
slw = ME.create_material_expression(m, unreal.MaterialExpressionSingleLayerWaterMaterialOutput, 100, 600)
for a, b in (('Back', 'ScatteringCoefficients'), ('Take', 'AbsorptionCoefficients')):
    if not (ME.connect_material_expressions(look, a, slw, b) or ME.connect_material_expressions(look, a, slw, b.replace('Coefficients', ' Coefficients'))): unreal.log_error('BAKU water: %s; pins %s' % (b, ME.get_material_expression_input_names(slw)))
c = ME.create_material_expression(m, unreal.MaterialExpressionConstant, -200, 900); c.set_editor_property('r', .35); names = [str(n) for n in ME.get_material_expression_input_names(slw)]; unreal.log('BAKU water pins ' + str(names)); [ME.connect_material_expressions(c, '', slw, n) for n in names if 'hase' in n]
if not ME.connect_material_property(look, 'Cover', MP.MP_OPACITY): unreal.log_error('BAKU water: opacity')
spec = ME.create_material_expression(m, unreal.MaterialExpressionConstant, -200, 1000); spec.set_editor_property('r', .255); ME.connect_material_property(spec, '', MP.MP_SPECULAR)
ME.recompile_material(m); L.save_loaded_asset(m, False); unreal.log('BAKU water ' + ('ready' if ok else 'INCOMPLETE'))
