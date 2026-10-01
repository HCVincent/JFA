"""Duplicate the corrected reference scene; change only the scaffold mode."""
import unreal,time,json
lib=unreal.EditorAssetLibrary
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
base='/Game/Diagnostics/CrazyIvy';dest=base+'/LV_ExploringIvy'
assert levels.load_level(dest) if lib.does_asset_exist(dest) else levels.new_level_from_template(dest,base+'/LV_CrazyIvyLivingVinesAdaptive')
art_path=base+'/DA_ExploringIvy'
art=unreal.load_asset(art_path)
if not art:art=lib.duplicate_asset('/LivingVines/Examples/CinematicStudy/DA_ClimbingCanopy',art_path)
assert art
art.set_editor_property('exploring_growth',True)
assert lib.save_loaded_asset(art)
fields=[a for a in actors.get_all_level_actors() if isinstance(a,unreal.LivingVineField)]
assert len(fields)==3
for f in fields:f.set_editor_property('art_preset',art);f.preview_garden()
handle=None;deadline=time.monotonic()+150
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
def finish(delta):
 if all(not f.is_garden_generating() for f in fields):
  unreal.unregister_slate_post_tick_callback(handle)
  try:
   assert levels.save_current_level()
   json.dump(dict(map=dest,preset=art_path,mode='incremental attached exploring tips',camera='identical to corrected adaptive reference scene',remaining='free flight/gravity/reattachment not implemented'),open(unreal.Paths.project_saved_dir()+'IvyAssetIsolation/exploring-fields.json','w'),indent=2)
   unreal.log('EXPLORING_STUDY_PASS')
  finally:unreal.EditorPythonScripting.set_keep_python_script_alive(False)
 elif time.monotonic()>deadline:
  unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('EXPLORING_STUDY_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
