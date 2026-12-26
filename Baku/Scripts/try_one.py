import unreal, os
R = os.path.normpath(os.path.join(unreal.SystemLibrary.get_project_directory(), '..', 'Export')); L = unreal.EditorAssetLibrary
mgr = unreal.InterchangeManager.get_interchange_manager_scripted()
for f, pipe in (('City/City_0_m6.gltf', True), ('City/City_0_m6.gltf', False), ('Props/Prop_bench.gltf', True)):
    p = unreal.ImportAssetParameters(); p.set_editor_property('is_automated', True)
    if pipe: p.set_editor_property('override_pipelines', [unreal.SoftObjectPath('/Game/Import/BakuPipeline.BakuPipeline')])
    s = unreal.InterchangeManager.create_source_data(os.path.join(R, f)); r = mgr.import_asset('/Game/Try', s, p); unreal.log('BAKU try %s %s -> %s' % (f, pipe, str(r)[:500])); unreal.log('BAKU can translate %s' % mgr.can_translate_source_data(s))
    unreal.log('BAKU list ' + str(L.list_assets('/Game/Try', True))[:400])
unreal.log('BAKU world ' + str(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()))
LE = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); unreal.log('BAKU new level ' + str(LE.new_level('/Game/Maps/Try'))); unreal.log('BAKU world ' + str(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()))
a = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0)); unreal.log('BAKU actor ' + str(a)); unreal.log('BAKU DONE')
