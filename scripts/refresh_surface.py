import unreal, time
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert sub.load_level('/Game/Maps/SurfaceGarden')
gardens=[a for a in unreal.EditorLevelLibrary.get_all_level_actors() if a.get_class().get_name()=='VineGarden']
assert len(gardens)==1
garden=gardens[0]
garden.preview_garden()
deadline=time.monotonic()+120
handle=None
def finish(delta):
    count=sum(c.get_instance_count() for c in garden.get_components_by_class(unreal.InstancedStaticMeshComponent))
    if count>0:
        unreal.unregister_slate_post_tick_callback(handle)
        assert sub.save_current_level()
        unreal.log('SURFACE_ROOTS_SAVED pcg_instances='+str(count))
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>deadline:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log_error('SURFACE_ROOTS_SAVE_FAILED PCG timeout')
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
handle=unreal.register_slate_post_tick_callback(finish)
