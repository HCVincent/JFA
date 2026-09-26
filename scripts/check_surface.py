import unreal
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert sub.load_level('/Game/Maps/SurfaceGarden')
actors=unreal.EditorLevelLibrary.get_all_level_actors()
gardens=[a for a in actors if a.get_class().get_name()=='VineGarden']
fields=[a for a in actors if a.get_class().get_name()=='MyceliumDemo']
cameras=[a for a in actors if isinstance(a,unreal.CineCameraActor)]
assert len(gardens)==1 and len(fields)==1 and len(cameras)==3
g=gardens[0]
assert g.get_editor_property('surface_growth') and g.get_editor_property('cinematic')
assert g.get_editor_property('support').get_num_sections()>=2
assert g.get_editor_property('vines').get_num_sections()>0
assert g.get_editor_property('assembly_graph') is not None
for name in ['stem_material','leaf_material','leaf_mesh','wall_material','bark_material']:assert g.get_editor_property(name) is not None
count=sum(c.get_instance_count() for c in g.get_components_by_class(unreal.InstancedStaticMeshComponent))
assert count>0
assert sum(1 for a in cameras if a.get_editor_property('auto_activate_for_player')==unreal.AutoReceiveInput.PLAYER0)==1
assert set(str(t) for a in cameras for t in a.tags)==set(['CinemaCamera0','CinemaCamera1','CinemaCamera2'])
for a in cameras:
    pp=a.get_cine_camera_component().get_editor_property('post_process_settings')
    assert pp.get_editor_property('dynamic_global_illumination_method')==unreal.DynamicGlobalIlluminationMethod.LUMEN
assert len([a for a in actors if a.get_actor_label().startswith('Sylva /')])>180
unreal.log('SURFACE_REOPEN_PASS saved support/stems/PCG/materials/three cameras, instances='+str(count))
