import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assert levels.load_level('/LivingVines/Examples/CinematicStudy/LV_NaturalSkeleton')
fields=[a for a in actors.get_all_level_actors() if isinstance(a,unreal.LivingVineField)]
assert len(fields)==8
for a in fields:
    p=a.art_preset;assert p and a.support_data and p.leaf_density==0 and a.random_seed==317
    mode=unreal.LivingVineSkeletonMode.LEGACY if 'Legacy' in a.get_actor_label() else unreal.LivingVineSkeletonMode.NATURAL_SURFACE
    assert p.skeleton_mode==mode
unreal.log('NATURAL_SKELETON_REOPEN_PASS')
