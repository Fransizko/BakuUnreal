"""Pictures of the city and the water without starting the game: sea_look.py. Views come from Logs/look.json, pictures go to Shots. No trees, people or lamps."""
import unreal, os, json, struct, math
P = unreal.SystemLibrary.get_project_directory(); ROOT = os.path.normpath(os.path.join(P, '..')); L = unreal.EditorAssetLibrary
V = lambda x, y, z: unreal.Vector(-x * 100, z * 100, y * 100)
# a net of water, 1 m near the middle
def net(path, n=300, c=1.4):
    pos, ix = [], []
    k = lambda i: (i - n / 2) * c * (1 + (abs(i - n / 2) / (n / 2)) ** 3 * 9)
    for j in range(n + 1):
        for i in range(n + 1): pos += [k(i), 0.0, k(j)]
    for j in range(n):
        for i in range(n): a = j * (n + 1) + i; ix += [a, a + n + 1, a + 1, a + 1, a + n + 1, a + n + 2]
    q = len(pos) // 3; b = struct.pack('<%df' % len(pos), *pos) + struct.pack('<%df' % (q * 3), *([0.0, 1.0, 0.0] * q)) + struct.pack('<%df' % (q * 2), *([0.0] * (q * 2))) + struct.pack('<%dI' % len(ix), *ix); o = [0, q * 12, q * 24, q * 32]; m = max(pos)
    g = {'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0, 'name': 'SeaTest'}], 'meshes': [{'name': 'SeaTest', 'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1, 'TEXCOORD_0': 2}, 'indices': 3, 'material': 0, 'mode': 4}]}], 'materials': [{'name': 'M_white'}], 'buffers': [{'uri': 'SeaTest.bin', 'byteLength': len(b)}], 'bufferViews': [{'buffer': 0, 'byteOffset': o[0], 'byteLength': q * 12}, {'buffer': 0, 'byteOffset': o[1], 'byteLength': q * 12}, {'buffer': 0, 'byteOffset': o[2], 'byteLength': q * 8}, {'buffer': 0, 'byteOffset': o[3], 'byteLength': len(ix) * 4}], 'accessors': [{'bufferView': 0, 'componentType': 5126, 'count': q, 'type': 'VEC3', 'min': [-m, 0, -m], 'max': [m, 0, m]}, {'bufferView': 1, 'componentType': 5126, 'count': q, 'type': 'VEC3'}, {'bufferView': 2, 'componentType': 5126, 'count': q, 'type': 'VEC2'}, {'bufferView': 3, 'componentType': 5125, 'count': len(ix), 'type': 'SCALAR'}]}
    open(path + '.bin', 'wb').write(b); open(path + '.gltf', 'w').write(json.dumps(g))
src = os.path.join(ROOT, 'Logs', 'SeaTest'); net(src); to = '/Game/Developers/SeaTest'; unreal.BakuMaker.make(src.replace('\\', '/') + '.gltf', '', to, {}, False); 
unreal.EditorLoadingAndSavingUtils.new_blank_map(False); water = unreal.load_asset('/Game/Materials/M_BakuWater'); sea = unreal.load_asset(to); AE = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
def put(mesh, at, mat=None): a = AE.spawn_actor_from_class(unreal.StaticMeshActor, at); a.static_mesh_component.set_static_mesh(mesh); [a.static_mesh_component.set_material(0, mat) if mat else None]; return a
sun = AE.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 30000), unreal.MathLibrary.make_rot_from_x(unreal.Vector(0.5547, 0.3775, -0.7415))); c = sun.get_component_by_class(unreal.DirectionalLightComponent); c.set_mobility(unreal.ComponentMobility.MOVABLE); c.set_editor_property('intensity', 90000.0); c.set_editor_property('atmosphere_sun_light', True)
AE.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)); sl = AE.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 5000)).get_component_by_class(unreal.SkyLightComponent); sl.set_mobility(unreal.ComponentMobility.MOVABLE); sl.set_editor_property('real_time_capture', True)
W = unreal.EditorLevelLibrary.get_editor_world(); rt = unreal.RenderingLibrary.create_render_target2d(W, 1280, 720, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
cap = AE.spawn_actor_from_class(unreal.SceneCapture2D, unreal.Vector(0, 0, 0)); cc = cap.get_component_by_class(unreal.SceneCaptureComponent2D); cc.set_editor_property('texture_target', rt); cc.set_editor_property('capture_source', unreal.SceneCaptureSource.SCS_FINAL_TONE_CURVE_HDR if False else unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR); cc.set_editor_property('capture_every_frame', False); cc.set_editor_property('capture_on_movement', False); cc.set_editor_property('always_persist_rendering_state', True); cc.set_editor_property('fov_angle', 70)
st = cc.get_editor_property('post_process_settings')
for k, v in (('auto_exposure_method', unreal.AutoExposureMethod.AEM_MANUAL), ('auto_exposure_bias', -14.3), ('auto_exposure_apply_physical_camera_exposure', False), ('motion_blur_amount', 0.0)): st.set_editor_property('override_' + k, True); st.set_editor_property(k, v)
cc.set_editor_property('post_process_settings', st); cc.set_editor_property('post_process_blend_weight', 1.0)
have = set()
def tile(r, i, j):
    for reg in r.split(','):
        for pre in ('City', 'Fine'):
            n = ('/Game/World/%s/%s_%d_%d' % (reg, pre, i, j)).replace('-', 'm')
            if n in have or not L.does_asset_exist(n): continue
            have.add(n); put(unreal.load_asset(n), V(i * 240, 0, j * 240))
def shot(name, eye, look, region):
    ei, ej = math.floor(look[0] / 240), math.floor(look[2] / 240)
    for i in range(ei - 1, ei + 2):
        for j in range(ej - 1, ej + 2): tile(region, i, j)
    s = put(sea, V(eye[0], 0, eye[2]), water); s.static_mesh_component.set_cast_shadow(False); cap.set_actor_location(V(*eye), False, False); cap.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(V(*eye), V(*look)), False)
    unreal.AutomationLibrary.finish_loading_before_screenshot(); unreal.log('BAKU bounds %s' % str(s.get_actor_bounds(False)))
    for k in range(6): cc.capture_scene()
    unreal.RenderingLibrary.export_render_target(W, rt, os.path.join(ROOT, 'Shots'), name + '.png'); f = os.path.join(ROOT, 'Shots', name); 
    if os.path.exists(f + '.png') is False and os.path.exists(f): os.replace(f, f + '.png')
    s.destroy_actor(); unreal.log('BAKU shot ' + name)
# the views: Logs/look.json [[name, [eye], [look], region], ...]
for q in json.load(open(os.path.join(ROOT, 'Logs', 'look.json'))): shot(q[0], q[1], q[2], q[3])
