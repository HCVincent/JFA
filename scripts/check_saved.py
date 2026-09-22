import unreal
sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert sub.load_level('/Game/Maps/Mycelium')
actors = unreal.EditorLevelLibrary.get_all_level_actors()
demos = [a for a in actors if a.get_class().get_name() == 'MyceliumDemo']
cameras = [a for a in actors if isinstance(a, unreal.CameraActor)]
assert len(demos) == 1 and len(cameras) == 1
assert demos[0].get_editor_property('surface_material').get_path_name() == '/Game/Materials/M_Mycelium.M_Mycelium'
cc = cameras[0].get_component_by_class(unreal.CameraComponent)
assert cc.get_editor_property('projection_mode') == unreal.CameraProjectionMode.ORTHOGRAPHIC
assert abs(cc.get_editor_property('ortho_width') - 1140) < 0.01
assert cameras[0].get_editor_property('auto_activate_for_player') == unreal.AutoReceiveInput.PLAYER0
mat = unreal.load_asset('/Game/Materials/M_Mycelium')
assert mat.get_editor_property('shading_model') == unreal.MaterialShadingModel.MSM_UNLIT
unreal.log('MYCELIUM_REOPEN_PASS saved actor, camera, material and map verified without regenerating')
# ExecutePythonScript owns engine shutdown.
