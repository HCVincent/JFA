"""Original neutral three-seed fixture with only ExploringGrowth enabled."""
import unreal,time
lib=unreal.EditorAssetLibrary;levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
dest='/Game/Diagnostics/CrazyIvy/LV_ExploringNeutral'
assert levels.load_level(dest) if lib.does_asset_exist(dest) else levels.new_level_from_template(dest,'/LivingVines/Examples/CinematicStudy/LV_ClimbingCanopy')
art=unreal.load_asset('/Game/Diagnostics/CrazyIvy/DA_ExploringIvy');assert art and art.get_editor_property('exploring_growth')
fields=[a for a in actors.get_all_level_actors() if isinstance(a,unreal.LivingVineField)];assert len(fields)==3
for f in fields:f.set_editor_property('art_preset',art);f.preview_garden()
unreal.EditorPythonScripting.set_keep_python_script_alive(True);handle=None;deadline=time.monotonic()+150
def finish(delta):
 if all(not f.is_garden_generating() for f in fields):
  unreal.unregister_slate_post_tick_callback(handle)
  try:assert levels.save_current_level();unreal.log('EXPLORING_NEUTRAL_PASS')
  finally:unreal.EditorPythonScripting.set_keep_python_script_alive(False)
 elif time.monotonic()>deadline:
  unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('EXPLORING_NEUTRAL_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
