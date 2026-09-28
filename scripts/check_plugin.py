import unreal
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/LivingVines/Examples/LV_Example')
fields=[a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if isinstance(a,unreal.LivingVineField)]
assert len(fields)==2
assert fields[0].get_actor_location()!=fields[1].get_actor_location()
bp=unreal.load_asset('/LivingVines/Blueprints/BP_LivingVineField')
assert bp
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
reg=unreal.AssetRegistryHelpers.get_asset_registry()
opts=unreal.AssetRegistryDependencyOptions(include_soft_package_references=True,include_hard_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
assets=reg.get_assets_by_path('/LivingVines',recursive=True)
assert len(assets)>=5
for a in assets:
    deps=reg.get_dependencies(a.package_name,opts)
    for d in deps:
        assert not str(d).startswith('/Game/'),str(a.package_name)+' depends on project '+str(d)
        assert not str(d).startswith('/Script/JFA'),str(a.package_name)+' depends on original code '+str(d)
unreal.log('LIVING_VINES_REOPEN_PASS fields=2 assets='+str(len(assets)))
