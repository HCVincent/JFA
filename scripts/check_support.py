import unreal
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/LivingVines/Examples/LV_Support')
fields=[a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if isinstance(a,unreal.LivingVineField)]
assert len(fields)==2
for a in fields:
    d=a.support_data
    assert d and d.active_nodes>0 and d.source_mesh
    a.preview_garden()
assert unreal.load_asset('/LivingVines/Examples/Support/SD_EngineCube')
unreal.log('LIVING_SUPPORT_REOPEN_PASS')

if 'LivingVinesHost' in unreal.Paths.project_dir():
    import time
    data,error=unreal.LivingVinesSupportBaker.bake_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'),24,True,'/Game/SupportAuthoring/SD_Cube_'+str(int(time.time())))
    assert data and data.active_nodes>0,error
    unreal.log('LIVING_SUPPORT_HOST_BAKE_PASS')
