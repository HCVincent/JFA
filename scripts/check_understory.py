import unreal
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert sub.load_level('/Game/Maps/Understory')
actors=unreal.EditorLevelLibrary.get_all_level_actors()
gardens=[a for a in actors if a.get_class().get_name()=='VineGarden']
fields=[a for a in actors if a.get_class().get_name()=='MyceliumDemo']
cameras=[a for a in actors if isinstance(a,unreal.CameraActor)]
assert len(gardens)==1 and len(fields)==1 and len(cameras)==3
g=gardens[0]
assert g.get_editor_property('assembly_graph') is not None
assert g.get_editor_property('vines').get_num_sections()>0
parts=g.get_components_by_class(unreal.InstancedStaticMeshComponent)
count=sum(c.get_instance_count() for c in parts)
assert count>0
for name in ['stem_material','leaf_material','leaf_mesh','leaf_mesh_b','rock_mesh']:assert g.get_editor_property(name) is not None
leaf=g.get_editor_property('leaf_material')
assert leaf.get_editor_property('used_with_instanced_static_meshes')
mel=unreal.MaterialEditingLibrary
mask=mel.get_material_property_input_node(leaf,unreal.MaterialProperty.MP_OPACITY_MASK)
inputs=[e for e in mel.get_inputs_for_material_expression(leaf,mask) if e and isinstance(e,unreal.MaterialExpressionTextureSample)]
assert any(e.get_editor_property('texture').get_name().endswith('_ART') and mel.get_input_node_output_name_for_material_expression(mask,e)=='R' for e in inputs), 'Blackberry opacity must use packed ART.R'
cc=cameras[0].get_component_by_class(unreal.CameraComponent)
assert g.get_editor_property('cinematic')
assert unreal.load_asset('/Game/Cinematic/SM_HeroFungus') is not None
assert len([a for a in actors if a.get_actor_label().startswith('Understory /')])>400
assert sum(1 for a in cameras if a.get_editor_property('auto_activate_for_player')==unreal.AutoReceiveInput.PLAYER0)==1
assert cc.get_editor_property('projection_mode')==unreal.CameraProjectionMode.PERSPECTIVE
assert set(str(t) for a in cameras for t in a.tags)==set(['CinemaCamera0','CinemaCamera1','CinemaCamera2'])
assert all(a.get_actor_forward_vector().z<-.2 for a in cameras)
for a in cameras:
    pp=a.get_cine_camera_component().get_editor_property('post_process_settings')
    assert pp.get_editor_property('dynamic_global_illumination_method')==unreal.DynamicGlobalIlluminationMethod.LUMEN
    assert pp.get_editor_property('override_dynamic_global_illumination_method')
unreal.log('CINEMA_REOPEN_PASS saved mesh sections, PCG graph, '+str(count)+' instances, materials and perspective camera')

# ExecutePythonScript performs the orderly engine exit after the script returns.
