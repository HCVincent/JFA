"""Apply the small-branch revision to a separate whole-plant comparison map."""
import unreal,time,os
climbing='-IvyClimbingStudy' in unreal.SystemLibrary.get_command_line()
if climbing:
 exec(compile(open(os.path.join(os.path.dirname(__file__),'create_climbing_leaf_kit.py'),encoding='utf-8').read(),'create_climbing_leaf_kit.py','exec'))
lib=unreal.EditorAssetLibrary;levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
climbing='-IvyClimbingStudy' in unreal.SystemLibrary.get_command_line()
base='/LivingVines/Examples/CinematicStudy';dst=base+('/LV_ClimbingCanopy' if climbing else '/LV_OrganizedCanopy')
if lib.does_asset_exist(dst):assert levels.load_level(dst)
else:assert levels.new_level_from_template(dst,base+'/LV_OrganizedCanopy' if climbing else base+'/LV_IvyCanopy')
preset_path=base+('/DA_ClimbingCanopy' if climbing else '/DA_OrganizedCanopy')
p=unreal.load_asset(preset_path) or lib.duplicate_asset(base+'/DA_CanopyDense',preset_path)
p.set_editor_property('organized_foliage',True);p.set_editor_property('description','Organized leaf phenotype and smooth render stems. Unaccepted art study.')
if climbing:
 p.set_editor_property('lateral_uplift',.78);p.set_editor_property('tip_leaf_falloff',.75);p.set_editor_property('leaf_separation',.48)
assert lib.save_loaded_asset(p)
pool=[unreal.load_asset('/LivingVines/Art/Meshes/SM_OrganizedIvy_'+n+('_V2' if climbing else '_V1')) for n in ['long','round','broad','small','fresh','young']]
assert all(pool)
fields=[]
for a in actors.get_all_level_actors():
 if isinstance(a,unreal.LivingVineField):
  for k,v in dict(art_preset=p,leaf_mesh=pool[0],leaf_mesh_b=pool[1],leaf_variants=pool[2:],leaf_material=unreal.load_asset('/LivingVines/Materials/'+('M_LV_ClimbingLeaf' if climbing else 'M_LV_OrganizedLeaf'))).items():a.set_editor_property(k,v)
  a.preview_garden();fields.append(a)
assert len(fields)==3
deadline=time.monotonic()+120;handle=None
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
def finish(delta):
 if all(not a.is_garden_generating() for a in fields):
  unreal.unregister_slate_post_tick_callback(handle)
  try:assert levels.save_current_level();unreal.log('ORGANIZED_CANOPY_ASSETS_PASS')
  finally:unreal.EditorPythonScripting.set_keep_python_script_alive(False)
 elif time.monotonic()>deadline:
  unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('ORGANIZED_CANOPY_ASSETS_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
