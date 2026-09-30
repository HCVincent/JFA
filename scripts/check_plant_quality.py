import unreal
lib=unreal.EditorAssetLibrary
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert sub.load_level('/LivingVines/Examples/LV_BotanicalStudy')
fields=[a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if isinstance(a,unreal.LivingVineField)]
assert len(fields)==2
for a in fields:
 assert a.get_editor_property('plant_development')
 assert a.get_editor_property('support_data') and a.get_editor_property('art_preset')
 assert a.get_editor_property('leaf_mesh').get_path_name().startswith('/LivingVines/')
 assert a.get_editor_property('leaf_mesh').get_bounds().box_extent.z>.15
 assert sum(c.get_instance_count() for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent))>0
reg=unreal.AssetRegistryHelpers.get_asset_registry();opts=unreal.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True)
todo=['/LivingVines/Examples/LV_BotanicalStudy'];checked=set()
while todo:
 p=str(todo.pop())
 if p in checked:continue
 checked.add(p)
 for dep in reg.get_dependencies(unreal.Name(p),opts):
  d=str(dep);assert not d.startswith('/Game/'),(p,d)
  if d.startswith('/LivingVines/'):todo.append(d)
assert len(checked)>15
unreal.log('LIVING_QUALITY_REOPEN_PASS dependency_packages='+str(len(checked)))
