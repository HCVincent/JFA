import unreal
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert sub.load_level('/LivingVines/Examples/LV_BakedStudy')
a=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
assert not any(isinstance(x,unreal.LivingVineField) for x in a)
plants=[x for x in a if isinstance(x,unreal.StaticMeshActor) and 'BakedPlant' in [str(t) for t in x.tags]]
assert len(plants)==3
for x in plants:
 m=x.static_mesh_component.static_mesh;assert m and len(m.get_editor_property('static_materials'))==2
 for sm in m.get_editor_property('static_materials'):
  mat=sm.get_editor_property('material_interface');assert mat and 'Baked' in mat.get_name()
reg=unreal.AssetRegistryHelpers.get_asset_registry();opts=unreal.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True)
todo=['/LivingVines/Examples/LV_BakedStudy'];checked=set()
while todo:
 p=str(todo.pop())
 if p in checked:continue
 checked.add(p)
 for dep in reg.get_dependencies(unreal.Name(p),opts):
  d=str(dep);assert not d.startswith('/Game/'),(p,d)
  assert 'M_LV_Botanical' not in d and 'BP_LivingVine' not in d and 'SD_' not in d,(p,d)
  if d.startswith('/LivingVines/'):todo.append(d)
assert len(checked)>10
assert sub.load_level('/LivingVines/Examples/LV_BakeWorkflow')
workflow=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
tools=[x for x in workflow if isinstance(x,unreal.LivingVinesBakeTool)]
assert len(tools)==1
assert tools[0].get_editor_property('source_field') in workflow
assert tools[0].get_editor_property('static_stem') and tools[0].get_editor_property('static_leaf')
unreal.log('LIVING_BAKE_REOPEN_PASS dependency_packages='+str(len(checked))+' workflow_tool=1')
