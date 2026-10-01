"""Re-use the stripped original scene and support transforms, replacing only generators."""
import unreal,json,os,time,math
lib=unreal.EditorAssetLibrary;levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
base='/Game/Diagnostics/CrazyIvy';dest=base+'/LV_CrazyIvyLivingVinesAdaptive'
if lib.does_asset_exist(dest):
 assert levels.load_level(dest)
 for a in actors.get_all_level_actors():
  if isinstance(a,(unreal.LivingVineField,unreal.LivingVinesExampleInput)) or a.get_actor_label().startswith(('CanopyFront','CanopySide','SceneMacro')):actors.destroy_actor(a)
else:assert levels.new_level_from_template(dest,base+'/LV_CrazyIvyScene')
world=unreal.EditorLevelLibrary.get_editor_world();world.get_world_settings().set_editor_property('default_game_mode',unreal.LivingVinesExampleGameMode)
data=json.load(open(os.path.join(os.path.dirname(__file__),'../docs/evidence/ivy-asset-isolation/scene-migration.json')))
original={a.get_actor_label():a for a in actors.get_all_level_actors()};assert not any('IvyGenerator' in a.get_class().get_name() for a in original.values())
class_path='/LivingVines/Blueprints/BP_LivingVineField.BP_LivingVineField_C';cls=unreal.load_class(None,class_path);assert cls
pool=[unreal.load_asset('/LivingVines/Art/Meshes/SM_OrganizedIvy_'+n+'_V2') for n in ['long','round','broad','small','fresh','young']]
preset=unreal.load_asset('/LivingVines/Examples/CinematicStudy/DA_ClimbingCanopy');fields=[];report=[]

def camera(tag,pos,target,fov=50):
 a=actors.spawn_actor_from_class(unreal.CameraActor,pos,unreal.MathLibrary.find_look_at_rotation(pos,target));a.set_actor_label(tag);a.tags=[tag]
 a.get_component_by_class(unreal.CameraComponent).set_editor_property('field_of_view',fov)
 if tag=='CanopyFront317':a.set_editor_property('auto_activate_for_player',unreal.AutoReceiveInput.PLAYER0)
 return a

for seed,label in [(317,'SM_block_ivy_wall_large_backing_01'),(911,'SM_block_ivy_curved_halo_backing_01'),(2027,'SM_block_ivy_house_small_backing_01')]:
 support=original[label];smc=support.get_component_by_class(unreal.StaticMeshComponent);mesh=smc.static_mesh;assert mesh
 dp=base+'/SD_Adaptive_'+str(seed);sd=unreal.load_asset(dp)
 # Exact original support. Wall/halo now fit at 30 cm; the larger house uses
 # 60 cm (30 cm honestly exceeds the unchanged 32768-node graph limit).
 spacing=60 if seed==2027 else 30
 if not sd:sd,error=unreal.LivingVinesSupportBaker.bake_static_mesh(mesh,spacing,True,dp);assert sd,error
 seeds=[r for r in data['removed'] if r.get('destination_mesh')==label];assert seeds,label
 transform=support.get_actor_transform()
 starts=[unreal.MathLibrary.inverse_transform_location(transform,unreal.Vector(*r['location'])) for r in seeds]
 field=actors.spawn_actor_from_class(cls,support.get_actor_location(),support.get_actor_rotation());field.set_actor_scale3d(support.get_actor_scale3d());field.set_actor_label('LivingVines_'+label);field.tags=['Canopy'+str(seed)]
 for k,v in dict(support_data=sd,art_preset=preset,art_seed=seed,random_seed=seed,plant_development=True,stem_material=unreal.load_asset('/LivingVines/Materials/M_LV_NaturalIvyStem'),leaf_material=unreal.load_asset('/LivingVines/Materials/M_LV_ClimbingLeaf'),leaf_mesh=pool[0],leaf_mesh_b=pool[1],leaf_variants=pool[2:],leaf_scale_multiplier=1.0,initial_plant_locations=starts,keep_cleared=True,root_limit=max(1,len(starts)),leaf_unfold_seconds=2.8,leaf_wind_amplitude=.08).items():field.set_editor_property(k,v)
 field.preview_garden();fields.append(field)
 # The original actor is the visible support; the field uses the exact same mesh/transform.
 field.get_editor_property('static_support').set_editor_property('hidden_in_game',True)
 field.get_editor_property('static_support').set_visibility(False)
 origin,extent=support.get_actor_bounds(False)
 # Correct vertical FOV for 16:9. Previous diagnostic close views are preserved
 # in the Aligned map; these views explicitly show the complete support.
 distance=max(extent.y/math.tan(math.radians(25)),extent.z/(math.tan(math.radians(25))*1080/1920))*1.18+extent.x
 camera('CanopyFront'+str(seed),origin+unreal.Vector(-distance,-distance*.08,extent.z*.1),origin)
 camera('CanopySide'+str(seed),origin+unreal.Vector(-distance*.72,distance*.62,extent.z*.2),origin)
 if seed==317:
  target=unreal.Vector(*seeds[0]['location'])+unreal.Vector(0,0,160)
  camera('SceneMacro',target+unreal.Vector(-180,-20,10),target,46)
 report.append(dict(seed=seed,actor=label,source=mesh.get_path_name(),root_count=len(starts),root_locations=[r['location'] for r in seeds],support_nodes=sd.active_nodes,target_edge_length_cm=sd.requested_edge_length))
actors.spawn_actor_from_class(unreal.LivingVinesExampleInput,unreal.Vector())
assert len(fields)==3
deadline=time.monotonic()+150;handle=None;unreal.EditorPythonScripting.set_keep_python_script_alive(True)
def finish(delta):
 if all(not a.is_garden_generating() for a in fields):
  unreal.unregister_slate_post_tick_callback(handle)
  try:
   assert levels.save_current_level()
   json.dump(dict(map=dest,fields=report,removed_ivy_generators=len(data['removed']),camera='16:9 support framing; wider than the preserved normal-fix comparison',lighting='original migrated actors and post process, project renderer unchanged'),open(unreal.Paths.project_saved_dir()+'IvyAssetIsolation/scene-fields.json','w'),indent=2)
   unreal.log('CRAZY_SCENE_COMPARISON_PASS')
  finally:unreal.EditorPythonScripting.set_keep_python_script_alive(False)
 elif time.monotonic()>deadline:
  unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('CRAZY_SCENE_COMPARISON_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
