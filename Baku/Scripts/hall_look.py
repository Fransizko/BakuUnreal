"""Pictures of a metro hall without starting the game and without any lamp: only what the surfaces give by themselves. hall_look.py <hall>"""
import unreal, os, sys
P = unreal.SystemLibrary.get_project_directory(); ROOT = os.path.normpath(os.path.join(P, '..')); ME = unreal.MaterialEditingLibrary
unreal.EditorLoadingAndSavingUtils.new_blank_map(False); AE = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); n = sys.argv[1] if len(sys.argv) > 1 else '7'; mesh = unreal.load_asset('/Game/Metro/Hall_s' + n)
def put(z):
    a = AE.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 60000, z)); a.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE); a.static_mesh_component.set_static_mesh(mesh); return a
put(130000); W = unreal.EditorLevelLibrary.get_editor_world(); rt = unreal.RenderingLibrary.create_render_target2d(W, 960, 540, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
cap = AE.spawn_actor_from_class(unreal.SceneCapture2D, unreal.Vector(-150, 63300, 130170)); cap.set_actor_rotation(unreal.Rotator(0, -4, -84), False); cc = cap.get_component_by_class(unreal.SceneCaptureComponent2D)
for k, v in (('texture_target', rt), ('capture_every_frame', False), ('capture_on_movement', False), ('always_persist_rendering_state', True), ('fov_angle', 80)): cc.set_editor_property(k, v)
st = cc.get_editor_property('post_process_settings')
for k, v in (('auto_exposure_method', unreal.AutoExposureMethod.AEM_MANUAL), ('auto_exposure_bias', -7.0), ('auto_exposure_apply_physical_camera_exposure', False), ('motion_blur_amount', 0.0)): st.set_editor_property('override_' + k, True); st.set_editor_property(k, v)
cc.set_editor_property('post_process_settings', st); cc.set_editor_property('post_process_blend_weight', 1.0)
for src, name in ((unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR, 'son'), (unreal.SceneCaptureSource.SCS_BASE_COLOR, 'reng')):
    cc.set_editor_property('capture_source', src); unreal.AutomationLibrary.finish_loading_before_screenshot()
    for k in range(5): cc.capture_scene()
    unreal.RenderingLibrary.export_render_target(W, rt, os.path.join(ROOT, 'Shots'), 'hall_%s.png' % name)
for m in ('M_MetroStone', 'M_AutoSolid'):
    x = unreal.load_asset('/Game/Autos/' + m); e = ME.get_material_property_input_node(x, unreal.MaterialProperty.MP_EMISSIVE_COLOR); unreal.log('BAKU %s emissive node %s, uses %s' % (m, e, [str(q) for q in ME.get_inputs_for_material_expression(x, e)] if e else None))
