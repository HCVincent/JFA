"""Small live branches under shared neutral lighting; historical canopy assets stay intact."""
import unreal, os, time
folder=os.path.dirname(__file__)
# Reuse atlas addressing and the established CPU/GPU pose convention.
exec(open(os.path.join(folder,'create_canopy_leaves.py'),encoding='utf-8').read().split('exec(source)')[0])
old="hue=custom(m,'return frac(sin(dot(Pivot,float3(.037,.043,.031)))*137.31);',{'Pivot':interp(m,pivot)},unreal.CustomMaterialOutputType.CMOT_FLOAT1)"
assert old in source
source=source.replace(old,"hue=interp(m,node(m,unreal.MaterialExpressionPerInstanceCustomData,data_index=1,const_default_value=.5))")
old_color="float old=smoothstep(.72,.98,Hue);float3 mature=lerp(D,dot(D,float3(.2126,.7152,.0722)).xxx,.12)*(.58+.08*Hue)*lerp(float3(1,1,1),float3(1.07,.92,.66),old);float3 young=D*float3(1.05,1.02,.88);return lerp(lerp(young,mature,smoothstep(.15,1,Open)),float3(.065,.082,.02),Petiole);"
new_color="float3 mature=D*lerp(float3(.89,.98,.87),float3(1.13,1.05,.83),Hue);float3 young=D*float3(1.18,1.10,.82);float3 c=lerp(lerp(young,mature,smoothstep(.15,1,Open)),float3(.105,.13,.035),Petiole);return Facing<0?lerp(c,dot(c,float3(.2126,.7152,.0722)).xxx,.25)*float3(1.10,1.14,1.06):c;"
assert old_color in source
source=source.replace(old_color,new_color).replace('TL*.38','TL*.60').replace('clamp(.5+R*.35,.5,.85)','clamp(.40+R*.34,.40,.78)').replace('-Map.y*.42,Map.x*.42','-Map.y*.28,Map.x*.28')
source=source.replace("{'D':d,'Hue':hue,'Open':age,'Petiole':petiole}","{'D':d,'Hue':hue,'Open':age,'Petiole':petiole,'Facing':node(m,unreal.MaterialExpressionTwoSidedSign)}")
exec(source)
leaf=leaf_material('M_LV_OrganizedLeaf',False)
baked_leaf=leaf_material('M_LV_OrganizedBakedLeaf',True)
pool=[]
for p in atlas_profiles:
 path='/LivingVines/Art/Meshes/SM_OrganizedIvy_'+p['name']+'_V1'
 mesh=unreal.load_asset(path)
 if not mesh:
  mesh,error=unreal.LivingVinesPlantAssets.create_canopy_leaf(p['variant'],unreal.Vector2D(*p['base']),p['tip_y'],p['min_y'],p['max_y'],[unreal.Vector2D(*s) for s in p['sections']],p['blade_length'],path,leaf,True)
  assert mesh,error
 assert mesh.get_num_lods()==3
 pool.append(mesh)
lib=unreal.EditorAssetLibrary
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
base='/LivingVines/Examples/CinematicStudy'
path=base+'/LV_LeafStudy'
if lib.does_asset_exist(path):assert levels.load_level(path)
else:assert levels.new_level(path)
for a in actors.get_all_level_actors():
 if not isinstance(a,(unreal.WorldSettings,unreal.Brush)):actors.destroy_actor(a)
world=unreal.EditorLevelLibrary.get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode',unreal.LivingVinesExampleGameMode)
presets=[]
for organized in [False,True]:
 name='DA_LeafStudyOrganized' if organized else 'DA_LeafStudyBaseline'
 p=unreal.load_asset(base+'/'+name) or lib.duplicate_asset(base+'/DA_CanopyDense',base+'/'+name)
 for k,v in dict(organized_foliage=organized,main_length=110.0,side_length=34.0,twig_length=14.0,internode_length=2.0,stem_radius=.25,branch_density=.45,leaf_spacing=5.4,leaf_density=1.4,leaf_scale=.82,outward_pitch=.35,meander=.20,direction_weight=.22,preferred_direction=unreal.Vector(.05,0,1),bud_delay=.18).items():p.set_editor_property(k,v)
 p.set_editor_property('description','Small branch comparison. Art work in progress, not M2 approval.')
 assert lib.save_loaded_asset(p);presets.append(p)
def spawn(cls,pos,label,rot=(0,0,0)):
 a=actors.spawn_actor_from_class(cls,unreal.Vector(*pos),unreal.Rotator(pitch=rot[0],yaw=rot[1],roll=rot[2]));a.set_actor_label(label);a.tags=[label];return a
def camera(tag,pos,target,fov):
 a=spawn(unreal.CameraActor,pos,tag);a.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(a.get_actor_location(),unreal.Vector(*target)),False)
 c=a.get_component_by_class(unreal.CameraComponent);c.set_editor_property('field_of_view',fov)
 pp=c.get_editor_property('post_process_settings')
 for k,v in dict(override_auto_exposure_min_brightness=True,override_auto_exposure_max_brightness=True,auto_exposure_min_brightness=1.0,auto_exposure_max_brightness=1.0,override_bloom_intensity=True,bloom_intensity=0.0,override_motion_blur_amount=True,motion_blur_amount=0.0).items():pp.set_editor_property(k,v)
 c.set_editor_property('post_process_settings',pp)
 return a
cls=unreal.load_class(None,'/LivingVines/Blueprints/BP_LivingVineField.BP_LivingVineField_C')
oldpool=[unreal.load_asset('/LivingVines/Art/Meshes/SM_NaturalIvyCanopy_'+p['name']+'_V1') for p in atlas_profiles]
neutral=unreal.load_asset(base+'/M_Neutral');fields=[]
for i,(tag,seed,organized) in enumerate([('Baseline',317,False),('Organized',317,True),('Variation',911,True)]):
 x=i*600;a=spawn(cls,(x,0,0),tag);meshes=pool if organized else oldpool
 for k,v in dict(support_data=unreal.load_asset(base+'/SD_CanopyWall'),art_preset=presets[int(organized)],art_seed=seed,random_seed=seed,plant_development=True,stem_material=unreal.load_asset('/LivingVines/Materials/M_LV_NaturalIvyStem'),leaf_material=leaf if organized else unreal.load_asset('/LivingVines/Materials/M_LV_CanopyLeaf'),leaf_mesh=meshes[0],leaf_mesh_b=meshes[1],leaf_variants=meshes[2:],leaf_scale_multiplier=1.0,initial_plant_locations=[unreal.Vector(0,0,10)],keep_cleared=True,root_limit=1,leaf_unfold_seconds=2.8,leaf_wind_amplitude=.08).items():a.set_editor_property(k,v)
 a.get_editor_property('static_support').set_material(0,neutral);a.preview_garden();fields.append(a)
 cam=camera('StudyFront'+tag,(x,-310,66),(x,0,66),42)
 if organized and i==1:cam.set_editor_property('auto_activate_for_player',unreal.AutoReceiveInput.PLAYER0)
 camera('StudySide'+tag,(x+190,-235,76),(x,0,66),42)
camera('IvyMacro',(600,-100,60),(600,0,60),38)
for label,rot,power in [('Key',(-42,40,0),3.5),('Fill',(-20,120,0),.6)]:
 c=spawn(unreal.DirectionalLight,(0,0,600),label,rot).get_component_by_class(unreal.DirectionalLightComponent)
 c.set_mobility(unreal.ComponentMobility.MOVABLE);c.set_editor_property('intensity',power);c.set_editor_property('light_source_angle',2.0)
 if label=='Fill':c.set_editor_property('cast_shadows',False)
sky=spawn(unreal.SkyLight,(0,0,600),'Ambient').get_component_by_class(unreal.SkyLightComponent)
sky.set_mobility(unreal.ComponentMobility.MOVABLE);sky.set_editor_property('source_type',unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP);sky.set_editor_property('cubemap',unreal.load_asset('/Engine/MapTemplates/Sky/DaylightAmbientCubemap'));sky.set_editor_property('intensity',.55)
spawn(unreal.LivingVinesExampleInput,(0,0,0),'MouseControls')
deadline=time.monotonic()+120;handle=None
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
def finish(delta):
 if all(not a.is_garden_generating() for a in fields):
  unreal.unregister_slate_post_tick_callback(handle)
  try:
   assert levels.save_current_level();unreal.log('IVY_LEAF_STUDY_ASSETS_PASS')
  finally:unreal.EditorPythonScripting.set_keep_python_script_alive(False)
 elif time.monotonic()>deadline:
  unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('IVY_LEAF_STUDY_ASSETS_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
