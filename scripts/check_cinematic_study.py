import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assert levels.load_level('/LivingVines/Examples/CinematicStudy/LV_CinematicStudy')
fields=[a for a in actors.get_all_level_actors() if isinstance(a,unreal.LivingVineField)]
assert len(fields)==8
for a in fields:
    assert a.support_data and a.support_data.active_nodes>0 and a.art_preset
    assert a.art_preset.leaf_density==0 and a.art_seed==317 and a.root_limit==1 and a.keep_cleared
    assert len(a.initial_plant_locations)==1
    expected=unreal.LivingVineSkeletonMode.LEGACY if 'Legacy' in a.get_actor_label() else unreal.LivingVineSkeletonMode.CONTINUOUS_SURFACE_STUDY
    assert a.art_preset.skeleton_mode==expected
    assert all(not str(d).startswith('/Game/') for d in unreal.EditorAssetLibrary.find_package_referencers_for_asset(a.support_data.get_path_name().split('.')[0],True))
assert len([a for a in actors.get_all_level_actors() if a.get_actor_label().startswith('IndependentGlass')])==2
unreal.log('CINEMATIC_STUDY_REOPEN_PASS fields=8 seed=317 bare=1 old_mode=preserved')
