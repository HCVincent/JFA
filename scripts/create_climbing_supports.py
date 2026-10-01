"""Apply the climbing recipe without changing the previous four-support fixture."""
import unreal,time
lib=unreal.EditorAssetLibrary
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
base='/LivingVines/Examples/CinematicStudy';dst=base+'/LV_ClimbingSupports'
if lib.does_asset_exist(dst):assert levels.load_level(dst)
else:assert levels.new_level_from_template(dst,base+'/LV_CanopySupports')
presets=[]
for name,values in [
 ('DA_ClimbingSparse',dict(branch_density=.9,leaf_density=1.15,leaf_spacing=7.0)),
 ('DA_ClimbingCanopy',dict(branch_density=1.55,leaf_density=1.8,leaf_spacing=4.8)),
 ('DA_ClimbingLedge',dict(branch_density=1.25,leaf_density=1.6,leaf_spacing=5.8,preferred_direction=unreal.Vector(.85,0,.25)))]:
 p=unreal.load_asset(base+'/'+name) or lib.duplicate_asset(base+'/DA_ClimbingCanopy',base+'/'+name)
 for k,v in values.items():p.set_editor_property(k,v)
 for k,v in dict(organized_foliage=True,lateral_uplift=.78,tip_leaf_falloff=.75,leaf_separation=.48).items():p.set_editor_property(k,v)
 assert lib.save_loaded_asset(p);presets.append(p)
pool=[unreal.load_asset('/LivingVines/Art/Meshes/SM_OrganizedIvy_'+name+'_V2') for name in ['long','round','broad','small','fresh','young']]
assert all(pool)
leaf=unreal.load_asset('/LivingVines/Materials/M_LV_ClimbingLeaf');assert leaf
fields=[]
for a in actors.get_all_level_actors():
 if isinstance(a,unreal.LivingVineField):
  tags=[str(t) for t in a.tags];row=1 if a.get_actor_location().y>1500 else 0
  for k,v in dict(art_preset=presets[2] if 'ArchLedge' in tags else presets[row],leaf_mesh=pool[0],leaf_mesh_b=pool[1],leaf_variants=pool[2:],leaf_material=leaf,plant_development=True).items():a.set_editor_property(k,v)
  a.preview_garden();fields.append(a)
assert len(fields)==8
deadline=time.monotonic()+120;handle=None;unreal.EditorPythonScripting.set_keep_python_script_alive(True)
def finish(delta):
 if all(not a.is_garden_generating() for a in fields):
  unreal.unregister_slate_post_tick_callback(handle)
  try:assert levels.save_current_level();unreal.log('CLIMBING_SUPPORTS_ASSETS_PASS')
  finally:unreal.EditorPythonScripting.set_keep_python_script_alive(False)
 elif time.monotonic()>deadline:
  unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('CLIMBING_SUPPORTS_ASSETS_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
