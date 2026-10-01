import unreal
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
base='/LivingVines/Examples/CinematicStudy'
assert levels.load_level(base+'/LV_IvyFoliage')
fields=[a for a in actors.get_all_level_actors() if isinstance(a,unreal.LivingVineField)]
assert len(fields)==8
for a in fields:
 assert a.art_preset.natural_foliage and a.art_preset.skeleton_mode==unreal.LivingVineSkeletonMode.NATURAL_SURFACE
 assert a.support_data and a.art_seed==317 and a.plant_development
 assert a.get_editor_property('leaf_mesh').get_num_lods()==3 and a.get_editor_property('leaf_mesh_b').get_num_lods()==3
 assert a.get_editor_property('leaf_material').get_path_name().startswith('/LivingVines/') and a.get_editor_property('stem_material').get_path_name().startswith('/LivingVines/')
snapshot=next(a for a in actors.get_all_level_actors() if 'IvySnapshot' in [str(t) for t in a.tags])
sm=snapshot.get_component_by_class(unreal.StaticMeshComponent).static_mesh
assert sm and sm.get_num_lods()>0
assert all(str(x.get_editor_property('material_interface').get_path_name()).startswith('/LivingVines/Materials/M_LV_NaturalIvyBaked') for x in sm.get_editor_property('static_materials'))
for name in ['DA_IvySparse','DA_IvyDense','DA_IvyLedge']:assert unreal.load_asset(base+'/'+name)
# Traverse saved dependencies: an isolated plugin must not need JFA /Game resources.
opts=unreal.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True)
reg=unreal.AssetRegistryHelpers.get_asset_registry();checked=set();todo=[unreal.Name(base+'/LV_IvyFoliage')]
while todo:
 p=str(todo.pop())
 if p in checked:continue
 checked.add(p)
 for d in reg.get_dependencies(unreal.Name(p),opts):
  ds=str(d);assert not ds.startswith('/Game/'),(p,ds)
  if ds.startswith('/LivingVines/'):todo.append(d)
unreal.log('IVY_FOLIAGE_REOPEN_PASS dependencies='+str(len(checked)))
