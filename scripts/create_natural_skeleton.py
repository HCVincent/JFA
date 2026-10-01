import unreal, time
assets=unreal.EditorAssetLibrary
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
base='/LivingVines/Examples/CinematicStudy'
src=base+'/LV_CinematicStudy';dst=base+'/LV_NaturalSkeleton'
if not assets.does_asset_exist(dst):assert levels.new_level_from_template(dst,src)
else:assert levels.load_level(dst)
path=base+'/DA_NaturalBare'
p=unreal.load_asset(path)
if not p:p=assets.duplicate_asset(base+'/DA_ContinuousBare',path)
p.set_editor_property('skeleton_mode',unreal.LivingVineSkeletonMode.NATURAL_SURFACE)
p.set_editor_property('description','M1 natural bare skeleton diagnostic; full cinematic ivy art remains in development.')
p.set_editor_property('main_length',560.0);p.set_editor_property('branch_density',1.55);p.set_editor_property('side_length',220.0);p.set_editor_property('twig_length',110.0)
assert assets.save_loaded_asset(p)
fields=[]
for a in actors.get_all_level_actors():
    if isinstance(a,unreal.CameraActor) and 'ArchSide1' in [str(t) for t in a.tags]:
        # The left upright faces into the arch (+X). The inherited negative-X
        # side camera saw its back, so inspect its attached inner face instead.
        a.set_actor_location(unreal.Vector(1270,2460,270),False,False)
        a.set_actor_rotation(unreal.Rotator(pitch=-2,yaw=134,roll=0),False)
    if isinstance(a,unreal.LivingVineField):
        if 'Continuous' in a.get_actor_label() or 'Natural' in a.get_actor_label():
            a.set_editor_property('art_preset',p);a.set_actor_label(a.get_actor_label().replace('Continuous','Natural'))
        a.preview_garden();fields.append(a)
deadline=time.monotonic()+120;handle=None
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
def finish(delta):
    if all(not a.is_garden_generating() for a in fields):
        unreal.unregister_slate_post_tick_callback(handle);assert levels.save_current_level();unreal.log('NATURAL_SKELETON_ASSETS_PASS');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>deadline:
        unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('NATURAL_SKELETON_ASSETS_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
