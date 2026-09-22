import unreal
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert sub.load_level('/Game/Maps/VineGarden')
actors=unreal.EditorLevelLibrary.get_all_level_actors()
gardens=[a for a in actors if a.get_class().get_name()=='VineGarden']
fields=[a for a in actors if a.get_class().get_name()=='MyceliumDemo']
cameras=[a for a in actors if isinstance(a,unreal.CameraActor)]
assert len(gardens)==1 and len(fields)==1 and len(cameras)==1
g=gardens[0]
assert g.get_editor_property('assembly_graph') is not None
assert g.get_editor_property('vines').get_num_sections()>0
parts=g.get_components_by_class(unreal.InstancedStaticMeshComponent)
count=sum(c.get_instance_count() for c in parts)
assert count>0
for name in ['stem_material','leaf_material','leaf_mesh','leaf_mesh_b','rock_mesh']:assert g.get_editor_property(name) is not None
leaf=g.get_editor_property('leaf_material')
assert leaf.get_editor_property('used_with_instanced_static_meshes')
cc=cameras[0].get_component_by_class(unreal.CameraComponent)
assert cc.get_editor_property('projection_mode')==unreal.CameraProjectionMode.PERSPECTIVE
assert cameras[0].get_editor_property('auto_activate_for_player')==unreal.AutoReceiveInput.PLAYER0
assert cameras[0].get_actor_forward_vector().z<-.6
unreal.log('VINE_REOPEN_PASS saved mesh sections, PCG graph, '+str(count)+' instances, materials and perspective camera')
# ExecutePythonScript owns engine shutdown.
