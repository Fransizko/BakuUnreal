# The cars: surfaces and pictures first, then the meshes in shares.  import_autos.py prep [fresh] | import_autos.py part <i> <n> [ids]
import unreal, json, os, sys, time, importlib
BAKU = os.path.dirname(os.path.normpath(os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())))).replace('\\', '/')   # project folder
sys.path.insert(0, os.path.join(unreal.SystemLibrary.get_project_directory(), 'Scripts')); import surfaces; importlib.reload(surfaces)
SRC = BAKU + '/Export/Cars/'; TEX = BAKU + '/Generator/Tools/data/cars/tex/'; TO = '/Game/Autos/'
A = unreal.AssetToolsHelpers.get_asset_tools(); L = unreal.EditorAssetLibrary; ME = unreal.MaterialEditingLibrary; P = unreal.MaterialProperty; t0 = time.time()
def say(*a): unreal.log('BAKU ' + ' '.join(str(x) for x in a) + '  [%.0f s]' % (time.time() - t0))
J = json.load(open(SRC + 'list.json', encoding='utf-8')); ARG = sys.argv[1:]; MODE = ARG[0]
def master(name, blend=None, unlit=False):
    p = TO + name; old = unreal.load_asset(p) if L.does_asset_exist(p) else None
    if old and 'fresh' not in ARG and name not in ARG: return old, False
    if old: ME.delete_all_material_expressions(old)
    m = old or A.create_asset(name, TO[:-1], unreal.Material, unreal.MaterialFactoryNew()); m.set_editor_property('used_with_instanced_static_meshes', True)
    if blend: m.set_editor_property('blend_mode', blend)
    if unlit: m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    return m, True
def N(m, c, x, y, **k):
    e = ME.create_material_expression(m, getattr(unreal, 'MaterialExpression' + c), x, y)
    for a, b in k.items(): e.set_editor_property(a, b)
    return e
def custom(m, code, ins, x=-350, y=0, kind=None):
    c = N(m, 'Custom', x, y); q = []
    for k, _ in ins: i = unreal.CustomInput(); i.set_editor_property('input_name', k); q.append(i)
    c.set_editor_property('inputs', q); c.set_editor_property('code', code); c.set_editor_property('output_type', kind or unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    for k, (e, pin) in ins:
        if not ME.connect_material_expressions(e, pin, c, k): unreal.log_error('BAKU car surface: %s not connected' % k)
    return c
def done(m): ME.recompile_material(m); L.save_loaded_asset(m, False)
F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
def masters():
    mood = unreal.load_asset('/Game/Materials/Mood2'); night = lambda m: (N(m, 'CollectionParameter', -900, 700, collection=mood, parameter_name='Night'), '')
    num = lambda m, n, v, y: (N(m, 'ScalarParameter', -900, y, parameter_name=n, default_value=v), '')
    m, new = master('M_AutoSolid')
    if new:
        v = N(m, 'VertexColor', -900, 0); base = custom(m, 'return W.z>70000?C:pow(C,2.2);', [('C', (v, '')), ('W', (N(m, 'WorldPosition', -900, 250), ''))], x=-600)   # the numbers are screen colours: without this rubber and black plastic were grey (the metro halls were lit for the old look)
        ME.connect_material_property(base, '', P.MP_BASE_COLOR); ME.connect_material_property(custom(m, 'return step(.55,A);', [('A', (v, 'A'))], y=200, kind=F1), '', P.MP_METALLIC); ME.connect_material_property(custom(m, 'return clamp(A>.55?1-(A-.6)/.35:1-(A-.02)/.42,.06,1);', [('A', (v, 'A'))], y=350, kind=F1), '', P.MP_ROUGHNESS); surfaces.sky(m, mood, (base, '')); done(m)
    m, new = master('M_AutoPic')
    if new:
        t = N(m, 'TextureSampleParameter2D', -900, 0, parameter_name='Base', texture=unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture')); d = N(m, 'PerInstanceCustomData3Vector', -900, 250, data_index=0); col = N(m, 'VectorParameter', -900, 400, parameter_name='Color', default_value=unreal.LinearColor(.5, .5, .5, 1))
        c = custom(m, 'float3 k=Own>.5?D:Col; float l=dot(T,float3(.3,.6,.1)); return lerp(T,k*saturate(.35+l*1.9),Paint);', [('T', (t, 'RGB')), ('D', (d, '')), ('Col', (col, '')), ('Own', num(m, 'UseInstance', 1, 520)), ('Paint', num(m, 'Paint', 0, 600))]); ME.connect_material_property(c, '', P.MP_BASE_COLOR); ME.connect_material_property(num(m, 'Rough', .42, 800)[0], '', P.MP_ROUGHNESS); surfaces.sky(m, mood, (c, '')); done(m)
    m, new = master('M_AutoGlass')
    if new:
        c = N(m, 'Constant3Vector', -500, 0, constant=unreal.LinearColor(.006, .008, .01, 1)); ME.connect_material_property(c, '', P.MP_BASE_COLOR); ME.connect_material_property(num(m, 'Rough', .035, 200)[0], '', P.MP_ROUGHNESS); ME.connect_material_property(num(m, 'Shine', .9, 300)[0], '', P.MP_SPECULAR); surfaces.sky(m, mood, (c, '')); done(m)
    m, new = master('M_AutoGlassClear', unreal.BlendMode.BLEND_TRANSLUCENT)
    if new:
        m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING); c = N(m, 'Constant3Vector', -500, 0, constant=unreal.LinearColor(.01, .014, .016, 1)); ME.connect_material_property(c, '', P.MP_BASE_COLOR); ME.connect_material_property(num(m, 'Rough', .04, 200)[0], '', P.MP_ROUGHNESS); ME.connect_material_property(num(m, 'Shine', .9, 300)[0], '', P.MP_SPECULAR); ME.connect_material_property(num(m, 'Opacity', .42, 400)[0], '', P.MP_OPACITY); done(m)
    m, new = master('M_AutoTail')
    if new:
        c = N(m, 'Constant3Vector', -500, 0, constant=unreal.LinearColor(.33, .006, .006, 1)); ME.connect_material_property(c, '', P.MP_BASE_COLOR); ME.connect_material_property(num(m, 'Rough', .12, 200)[0], '', P.MP_ROUGHNESS)
        g = custom(m, 'return float3(1,.03,.015)*(Ng*Own+Brake*lerp(9000,60,Ng));', [('Ng', night(m)), ('Own', num(m, 'NightLight', 14, 300)), ('Brake', num(m, 'Brake', 0, 400))], y=300); surfaces.sky(m, mood, (c, ''), (g, '')); done(m)
    m, new = master('M_AutoGlow', unreal.BlendMode.BLEND_ADDITIVE, True)
    if new:
        u = N(m, 'TextureCoordinate', -900, 0); col = N(m, 'VectorParameter', -900, 200, parameter_name='Color', default_value=unreal.LinearColor(1, .93, .8, 1)); c = custom(m, 'float2 q=(U-.5)*2; float r=saturate(1-length(q)); return Col*Ng*Power*(r*r*r+.8*smoothstep(.62,.8,r));', [('U', (u, '')), ('Col', (col, '')), ('Ng', night(m)), ('Power', num(m, 'Power', 90, 400))]); ME.connect_material_property(c, '', P.MP_EMISSIVE_COLOR); done(m)
    m, new = master('M_AutoPlate')
    if new:
        u = N(m, 'TextureCoordinate', -1300, 0); r = N(m, 'PerInstanceRandom', -1300, 150); q = custom(m, 'float k=floor(frac(R+Cell)*63.99); return (float2(fmod(k,8),floor(k/8))+saturate(U)*.98+.01)/8;', [('U', (u, '')), ('R', (r, '')), ('Cell', num(m, 'Cell', 0, 300))], x=-1050, kind=unreal.CustomMaterialOutputType.CMOT_FLOAT2)
        t = N(m, 'TextureSampleParameter2D', -800, 0, parameter_name='Base', texture=unreal.load_asset(TO + 'T_plates')); ME.connect_material_expressions(q, '', t, 'UVs'); ME.connect_material_property(t, 'RGB', P.MP_BASE_COLOR); ME.connect_material_property(num(m, 'Rough', .4, 500)[0], '', P.MP_ROUGHNESS); surfaces.sky(m, mood, (t, 'RGB')); done(m)
    m, new = master('M_StreetName')
    if new:
        u = N(m, 'TextureCoordinate', -1300, 0); d = N(m, 'PerInstanceCustomData', -1300, 150, data_index=0); q = custom(m, 'float r=floor(K*.5+.01),c=K-r*2; return float2((c+U.x)*.5,(r+U.y)/32);', [('U', (u, '')), ('K', (d, ''))], x=-1050, kind=unreal.CustomMaterialOutputType.CMOT_FLOAT2)
        t = N(m, 'TextureSampleParameter2D', -800, 0, parameter_name='Base', texture=unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture')); ME.connect_material_expressions(q, '', t, 'UVs'); ME.connect_material_property(t, 'RGB', P.MP_BASE_COLOR); ME.connect_material_property(num(m, 'Rough', .45, 500)[0], '', P.MP_ROUGHNESS); g = custom(m, 'return T*Ng*2.2;', [('T', (t, 'RGB')), ('Ng', night(m))], y=400); surfaces.sky(m, mood, (t, 'RGB'), (g, '')); done(m)
    m, new = master('M_Post')
    if new:
        c = N(m, 'Constant3Vector', -500, 0, constant=unreal.LinearColor(.12, .13, .14, 1)); ME.connect_material_property(c, '', P.MP_BASE_COLOR); ME.connect_material_property(num(m, 'Rough', .5, 200)[0], '', P.MP_ROUGHNESS); surfaces.sky(m, mood, (c, '')); done(m)
    m, new = master('M_MetroStone')
    if new:
        w = N(m, 'WorldPosition', -900, 0); n = N(m, 'VertexNormalWS', -900, 120); col = N(m, 'VectorParameter', -900, 240, parameter_name='Color', default_value=unreal.LinearColor(.7, .68, .62, 1))
        c = custom(m, '''struct F{float h(float3 p){return frac(sin(dot(p,float3(127.1,311.7,74.7)))*43758.5);} float n(float3 p){float3 i=floor(p),f=frac(p);f=f*f*(3-2*f);float a=lerp(lerp(lerp(h(i),h(i+float3(1,0,0)),f.x),lerp(h(i+float3(0,1,0)),h(i+float3(1,1,0)),f.x),f.y),lerp(lerp(h(i+float3(0,0,1)),h(i+float3(1,0,1)),f.x),lerp(h(i+float3(0,1,1)),h(i+1),f.x),f.y),f.z);return a;}}f;
float3 p=W/100; float a=f.n(p*1.3)*.5+f.n(p*3.1)*.3+f.n(p*7)*.2; float v=1-abs(sin((p.x+p.y*.7+p.z*1.3+a*4.2)*1.9)); v=pow(saturate(v),14); float3 c=Col*(.86+.26*a)*(1-(Tile>.05?.1:0)*v); if(Tile>.05){float3 q=abs(frac(p/Tile)-.5)*Tile; float3 b=abs(Nr); float e=1; if(b.z>.7) e=min(Tile*.5-q.x,Tile*.5-q.y); else e=min(Tile*.5-q.z,b.x>.7?Tile*.5-q.y:Tile*.5-q.x); float3 id=floor(p/Tile); c*=.93+.12*f.h(id); c*=lerp(.62,1,smoothstep(.002,.007,e));} return c;''', [('W', (w, '')), ('Nr', (n, '')), ('Col', (col, '')), ('Tile', num(m, 'Tile', .6, 400))]); ME.connect_material_property(c, '', P.MP_BASE_COLOR); ME.connect_material_property(num(m, 'Rough', .3, 600)[0], '', P.MP_ROUGHNESS); surfaces.sky(m, mood, (c, '')); done(m)
    m, new = master('M_MetroLamp', None, True)
    if new: ME.connect_material_property(custom(m, 'return float3(1,.96,.88)*(W.z>70000?Power:lerp(4000,26,Ng));', [('W', (N(m, 'WorldPosition', -900, 0), '')), ('Ng', night(m)), ('Power', num(m, 'Power', 420, 300))]), '', P.MP_EMISSIVE_COLOR); done(m)
    m, new = master('M_MetroAmber', None, True)
    if new: c = N(m, 'Constant3Vector', -500, 0, constant=unreal.LinearColor(130, 66, 6, 1)); ME.connect_material_property(c, '', P.MP_EMISSIVE_COLOR); done(m)
    for n, k in (('M_MetroWarm', (46, 38, 25)), ('M_MetroSky', (24, 31, 40))):   # shades that glow softly; the sky over the open platforms
        m, new = master(n, None, True)
        if new: m.set_editor_property('two_sided', True); c = N(m, 'Constant3Vector', -500, 0, constant=unreal.LinearColor(*k, 1)); ME.connect_material_property(c, '', P.MP_EMISSIVE_COLOR); done(m)
    m, new = master('M_MetroSign', unreal.BlendMode.BLEND_MASKED)   # letters and plates on the wall: what is black in the picture is not there
    if new:
        t = N(m, 'TextureSampleParameter2D', -900, 0, parameter_name='Base', texture=unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture')); ME.connect_material_property(t, 'RGB', P.MP_BASE_COLOR); ME.connect_material_property(custom(m, 'return max(T.r,max(T.g,T.b))*9;', [('T', (t, 'RGB'))], y=200, kind=F1), '', P.MP_OPACITY_MASK); ME.connect_material_property(num(m, 'Rough', .3, 350)[0], '', P.MP_ROUGHNESS); g = custom(m, 'return T*12;', [('T', (t, 'RGB'))], y=450); surfaces.sky(m, mood, (t, 'RGB'), (g, '')); done(m)
    m, new = master('M_MetroGlass', unreal.BlendMode.BLEND_TRANSLUCENT, True)   # windows of the train: a thin dark pane that is brighter from the side
    if new:
        m.set_editor_property('use_translucency_vertex_fog', False); f = custom(m, 'return pow(1-saturate(abs(dot(normalize(V),normalize(Nr)))),4);', [('V', (N(m, 'CameraVectorWS', -900, 0), '')), ('Nr', (N(m, 'VertexNormalWS', -900, 150), ''))], kind=F1); ME.connect_material_property(custom(m, 'return float3(16,18,20)*F;', [('F', (f, ''))], x=-100), '', P.MP_EMISSIVE_COLOR); ME.connect_material_property(custom(m, 'return .16+.5*F;', [('F', (f, ''))], x=-100, y=200, kind=F1), '', P.MP_OPACITY); done(m)
    m, new = master('M_MetroStop', None, True)
    if new: c = N(m, 'Constant3Vector', -500, 0, constant=unreal.LinearColor(150, 3, 2, 1)); ME.connect_material_property(c, '', P.MP_EMISSIVE_COLOR); done(m)
    m, new = master('M_MetroBoard')
    if new:
        t = N(m, 'TextureSampleParameter2D', -900, 0, parameter_name='Base', texture=unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture')); ME.connect_material_property(t, 'RGB', P.MP_BASE_COLOR); ME.connect_material_property(num(m, 'Rough', .35, 200)[0], '', P.MP_ROUGHNESS); g = custom(m, 'return T*(W.z>70000?(W.y>0?34:24):Ng*14);', [('T', (t, 'RGB')), ('W', (N(m, 'WorldPosition', -900, 400), '')), ('Ng', night(m))], y=300); surfaces.sky(m, mood, (t, 'RGB'), (g, '')); done(m)
    m, new = master('M_MetroTunnel', None, True)
    if new:
        m.set_editor_property('two_sided', True)
        u = N(m, 'TextureCoordinate', -900, 0); c = custom(m, 'float x=U.x+Shift; float y=U.y; float r=frac(x/1.2); float3 c=float3(.5,.48,.45)*(.55+.45*smoothstep(0,.06,r)*smoothstep(1,.94,r))*(.4+.6*frac(sin(floor(x/1.2)*12.9)*43.7)); c*=.35+.4*step(abs(y-1.2),.05)+.4*step(abs(y-1.5),.04); float d=abs(frac(x/14)-.5)*14; float l=exp(-d*d*3)*exp(-pow((y-2.6)*2.4,2)); return Stand>.5?float3(46,44,40)*(.35+.3*step(.5,frac(U.x/3)))+c*8:c*7+float3(1,.8,.5)*l*900;', [('U', (u, '')), ('Shift', num(m, 'Shift', 0, 200)), ('Stand', num(m, 'Stand', 0, 300))]); ME.connect_material_property(c, '', P.MP_EMISSIVE_COLOR); done(m)
    m, new = master('M_MetroM')
    if new:
        c = N(m, 'Constant3Vector', -500, 0, constant=unreal.LinearColor(.85, .85, .85, 1)); ME.connect_material_property(c, '', P.MP_BASE_COLOR); g = custom(m, 'return float3(1,1,1)*Ng*16;', [('Ng', night(m))], y=300); surfaces.sky(m, mood, (c, ''), (g, '')); done(m)
def metro():
    S = TO; k = {'wall': S + 'M_MetroStone', 'column': S + 'M_MetroStone', 'floor': S + 'M_MetroStone', 'ceil': S + 'M_MetroStone', 'accent': S + 'M_MetroStone', 'stone': S + 'M_MetroStone', 'lamp': S + 'M_MetroLamp', 'solid': S + 'M_AutoSolid', 'glass': S + 'M_MetroGlass', 'tunnel': S + 'M_MetroTunnel', 'glowwhite': S + 'M_MetroM', 'head': S + 'M_MetroLamp', 'amber': S + 'M_MetroAmber', 'warm': S + 'M_MetroWarm', 'sky': S + 'M_MetroSky', 'letters': S + 'M_MetroSign', 'plates': S + 'M_MetroSign'}
    for b in ('name', 'way0', 'way1', 'exit', 'line', 'led', 'dest', 'screen', 'sos', 'memo0', 'memo1'): k[b] = S + 'M_MetroBoard'
    look = {'T_' + a: unreal.load_asset(b) for a, b in k.items()}
    for n in ['Hall_s%d' % i for i in range(27)] + ['Coach', 'Entrance', 'Pyramid']:
        if not unreal.BakuMaker.make(BAKU + '/Export/Metro/' + n + '.gltf', '', '/Game/Metro/' + n, look, True): unreal.log_error('BAKU metro shape failed ' + n)
    for n in ('Train_head', 'Train_mid', 'Train_door', 'Train_doorB'):
        if not unreal.BakuMaker.make(BAKU + '/Export/Metro/' + n + '.gltf', '', '/Game/Metro/' + n, look, False): unreal.log_error('BAKU metro train failed ' + n)
    say('METRO SHAPES')
def picture(f, name, most=1024):
    p = TO + 'T/' + name if name != 'T_plates' else TO + name
    if L.does_asset_exist(p) and 'fresh' not in ARG: return unreal.load_asset(p)
    t = unreal.AssetImportTask(); t.set_editor_property('filename', f); t.set_editor_property('destination_path', os.path.dirname(p)); t.set_editor_property('destination_name', name); t.set_editor_property('automated', True); t.set_editor_property('replace_existing', True); t.set_editor_property('save', False); A.import_asset_tasks([t]); x = unreal.load_asset(p)
    if not x: unreal.log_error('BAKU picture ' + f); return None
    x.set_editor_property('max_texture_size', most); x.set_editor_property('srgb', True); L.save_loaded_asset(x, False); return x
def instance(name, parent, **k):
    p = TO + 'M/' + name; i = unreal.load_asset(p) if L.does_asset_exist(p) else A.create_asset(name, TO + 'M', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); ME.set_material_instance_parent(i, unreal.load_asset(TO + parent))
    for a, b in k.items():
        if isinstance(b, (int, float)): ME.set_material_instance_scalar_parameter_value(i, a, float(b))
        elif isinstance(b, unreal.LinearColor): ME.set_material_instance_vector_parameter_value(i, a, b)
        elif b: ME.set_material_instance_texture_parameter_value(i, a, b)
    ME.update_material_instance(i); L.save_loaded_asset(i, False); return i
SHARED = {'A_paint': '/Game/Materials/M_BakuCarPaint', 'A_solid': TO + 'M_AutoSolid', 'A_glass': TO + 'M_AutoGlass', 'A_tail': TO + 'M_AutoTail', 'A_plate': TO + 'M_AutoPlate', 'A_headglow': TO + 'M/MI_headglow', 'A_tailglow': TO + 'M/MI_tailglow', 'A_lens': TO + 'M_AutoGlass'}
if MODE == 'prep':
    picture(SRC + 'plates.png', 'T_plates', 2048); masters(); instance('MI_headglow', 'M_AutoGlow', Color=unreal.LinearColor(1, .93, .8, 1), Power=90); instance('MI_tailglow', 'M_AutoGlow', Color=unreal.LinearColor(1, .03, .01, 1), Power=22)
    for q in J['pics']:
        n = q.rsplit('.', 1)[0]; car, k = n.rsplit('_', 1); o = json.load(open(BAKU + '/Generator/Tools/data/cars/out/%s.json' % car)); slot = o['pics'].index(q); instance('MI_%s_%d' % (car, slot), 'M_AutoPic', Base=picture(TEX + q, 'T_' + n), Paint=1 if car == 'blackcab' and slot == o['paintPic'] else 0)
    metro(); say('car surfaces', len(J['pics']))
else:
    i, n = int(ARG[1]), int(ARG[2]); only = ARG[3].split(',') if len(ARG) > 3 else None; ids = [q for q in J['ids'] + ['metro'] if not only or q in only][i::n]; made = 0
    for q in ids:
        o = json.load(open(BAKU + '/Generator/Tools/data/cars/out/%s.json' % q)); look = {k: unreal.load_asset(v) for k, v in SHARED.items()}
        for s in range(len(o['pics'])): look['A_%s_%d' % (q, s)] = unreal.load_asset(TO + 'M/MI_%s_%d' % (q, s))
        for name, far in (('Car_', '|'.join(SRC + '%s_%s.gltf' % (f, q) for f in ('Far1', 'Far2'))), ('Wheel_', SRC + 'WheelFar_%s.gltf' % q), ('Room_', '')):
            if name == 'Room_' and q not in J['room']: continue
            t = unreal.BakuMaker.make(SRC + name + q + '.gltf', far, TO + name + q, look, False); made += 1
            if not t: unreal.log_error('BAKU car mesh failed ' + name + q)
        say('car', q)
    say('CAR MESHES', made)
