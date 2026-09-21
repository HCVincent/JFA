import unreal
sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
sub.new_level('/Game/Maps/Mycelium')
cam = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.CameraActor, unreal.Vector(0, 0, 1400), unreal.Rotator(-90, 0, 0))
cam.set_actor_label('Mycelium presentation camera')
cam.set_editor_property('auto_activate_for_player', unreal.AutoReceiveInput.PLAYER0)
sub.save_current_level()
unreal.log('JFA_BASELINE_MAP_SAVED')
