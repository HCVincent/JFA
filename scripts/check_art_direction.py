import unreal
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/LivingVines/Examples/LV_ArtDirection')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
fields=[a for a in actors if isinstance(a,unreal.LivingVineField)]
assert len(fields)==3
for a in fields:
    assert a.support_data and a.art_preset and a.apply_art_direction()
    assert not a.art_direction_error
assert len([a for a in actors if isinstance(a,unreal.LivingVineGuideVolume)])==2
for name in ['DA_Climber','DA_Creeper','DA_Sparse']:assert unreal.load_asset('/LivingVines/Art/Presets/'+name)
unreal.log('LIVING_ART_REOPEN_PASS')
