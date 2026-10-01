"""Independent whole-plant morphology study. Never overwrites M1/M2 fixtures."""
import unreal,time,os
exec(compile(open(os.path.join(os.path.dirname(__file__),'create_canopy_leaves.py'),encoding='utf-8').read(),'create_canopy_leaves.py','exec'))
# The same procedural plant is photographed against a real stone material.
stone=material('M_LV_CanopyStone')
stone_uv=node(stone,unreal.MaterialExpressionTextureCoordinate,u_tiling=.5,v_tiling=.5)
stone_d=tex(stone,'/LivingVines/Art/Textures/T_ujdiddfew_4K_B')
stone_n=tex(stone,'/LivingVines/Art/Textures/T_ujdiddfew_4K_N',True)
stone_o=tex(stone,'/LivingVines/Art/Textures/T_ujdiddfew_4K_ORM');stone_o.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
for t in [stone_d,stone_n,stone_o]:link(stone_uv,'',t,'UVs')
stone_color=custom(stone,'return lerp(D*.8,float3(.43,.39,.30),.48);',{'D':stone_d})
stone_normal=custom(stone,'return normalize(float3(N.xy*.5,N.z));',{'N':stone_n})
out(stone_color,'',unreal.MaterialProperty.MP_BASE_COLOR);out(stone_normal,'',unreal.MaterialProperty.MP_NORMAL)
out(stone_o,'G',unreal.MaterialProperty.MP_ROUGHNESS);out(stone_o,'R',unreal.MaterialProperty.MP_AMBIENT_OCCLUSION);out(const(stone,.22),'',unreal.MaterialProperty.MP_SPECULAR);save(stone)
lib=unreal.EditorAssetLibrary
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
base='/LivingVines/Examples/CinematicStudy'
path=base+'/LV_IvyCanopy'
if lib.does_asset_exist(path):assert levels.load_level(path)
else:assert levels.new_level(path)
for a in actors.get_all_level_actors():
 if not isinstance(a,(unreal.WorldSettings,unreal.Brush)):actors.destroy_actor(a)
world=unreal.EditorLevelLibrary.get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode',unreal.LivingVinesExampleGameMode)
m=unreal.load_asset(base+'/SM_CanopyWall')
if not m:
 v=[(-150,0,0),(150,0,0),(-150,0,300),(150,0,300),(150,65,0),(150,65,300)]
 t=[(0,1,2),(1,3,2),(1,4,3),(4,5,3)]
 m,error=unreal.LivingVinesSupportBaker.create_proxy_mesh([unreal.Vector(*p) for p in v],[unreal.IntVector(*f) for f in t],base+'/SM_CanopyWall');assert m,error
d=unreal.load_asset(base+'/SD_CanopyWall')
if not d:d,error=unreal.LivingVinesSupportBaker.bake_static_mesh(m,18,True,base+'/SD_CanopyWall');assert d,error
p=unreal.load_asset(base+'/DA_CanopyDense') or lib.duplicate_asset(base+'/DA_IvyDense',base+'/DA_CanopyDense')
for k,v in dict(natural_canopy=True,natural_foliage=True,main_length=460.0,side_length=185.0,twig_length=58.0,internode_length=3.0,stem_radius=.85,branch_density=1.55,leaf_spacing=4.8,leaf_density=1.8,leaf_scale=1.0,outward_pitch=.32,meander=.45,direction_weight=.035,preferred_direction=unreal.Vector(.15,0,1),bud_delay=.18).items():p.set_editor_property(k,v)
p.set_editor_property('description','M2 canopy work in progress: axes / spreading laterals / bearing shoots. Not art-accepted.')
assert lib.save_loaded_asset(p)
def spawn(cls,pos,label,rot=(0,0,0)):
 a=actors.spawn_actor_from_class(cls,unreal.Vector(*pos),unreal.Rotator(pitch=rot[0],yaw=rot[1],roll=rot[2]));a.set_actor_label(label);a.tags=[label];return a
def camera(label,pos,target,fov):
 a=spawn(unreal.CameraActor,pos,label);a.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(a.get_actor_location(),unreal.Vector(*target)),False)
 c=a.get_component_by_class(unreal.CameraComponent);c.set_editor_property('field_of_view',fov)
 pp=c.get_editor_property('post_process_settings')
 for k,v in dict(override_auto_exposure_min_brightness=True,override_auto_exposure_max_brightness=True,auto_exposure_min_brightness=1.0,auto_exposure_max_brightness=1.0,override_bloom_intensity=True,bloom_intensity=0.0,override_motion_blur_amount=True,motion_blur_amount=0.0).items():pp.set_editor_property(k,v)
 c.set_editor_property('post_process_settings',pp);return a
cls=unreal.load_class(None,'/LivingVines/Blueprints/BP_LivingVineField.BP_LivingVineField_C')
neutral=unreal.load_asset(base+'/M_Neutral');fields=[]
for i,seed in enumerate([317,911,2027]):
 x=i*1200;a=spawn(cls,(x,0,0),'Canopy'+str(seed))
 for k,v in dict(support_data=d,art_preset=p,art_seed=seed,random_seed=seed,plant_development=True,stem_material=unreal.load_asset('/LivingVines/Materials/M_LV_NaturalIvyStem'),leaf_material=unreal.load_asset('/LivingVines/Materials/M_LV_NaturalIvyLeaf'),leaf_mesh=unreal.load_asset('/LivingVines/Art/Meshes/SM_NaturalIvyLeafV4'),leaf_mesh_b=unreal.load_asset('/LivingVines/Art/Meshes/SM_NaturalIvyYoungLeafV4'),leaf_scale_multiplier=1.0,initial_plant_locations=[unreal.Vector(-75,0,10)],keep_cleared=True,root_limit=1,leaf_unfold_seconds=2.8,leaf_wind_amplitude=.18).items():a.set_editor_property(k,v)
 pool=[unreal.load_asset('/LivingVines/Art/Meshes/SM_NaturalIvyCanopy_'+name+'_V1') for name in ['long','round','broad','small','fresh','young']]
 a.set_editor_property('leaf_mesh',pool[0]);a.set_editor_property('leaf_mesh_b',pool[1]);a.set_editor_property('leaf_variants',pool[2:]);a.set_editor_property('leaf_material',unreal.load_asset('/LivingVines/Materials/M_LV_CanopyLeaf'))
 a.get_editor_property('static_support').set_material(0,neutral);a.preview_garden();fields.append(a)
 cam=camera('CanopyFront'+str(seed),(x,-700,158),(x,0,150),49)
 if i==0:cam.set_editor_property('auto_activate_for_player',unreal.AutoReceiveInput.PLAYER0)
 camera('CanopySide'+str(seed),(x-420,-530,160),(x,0,150),49)
floor=spawn(unreal.StaticMeshActor,(1200,0,-6),'Floor');floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'));floor.set_actor_scale3d(unreal.Vector(36,10,.1));floor.static_mesh_component.set_material(0,neutral)
for label,rot,power in [('Key',(-42,40,0),3.5),('Fill',(-20,120,0),.6)]:
 a=spawn(unreal.DirectionalLight,(0,0,800),label,rot);c=a.get_component_by_class(unreal.DirectionalLightComponent);c.set_mobility(unreal.ComponentMobility.MOVABLE);c.set_editor_property('intensity',power)
 if label=='Fill':c.set_editor_property('cast_shadows',False)
 c.set_editor_property('light_source_angle',2.0)
sky=spawn(unreal.SkyLight,(0,0,800),'Ambient').get_component_by_class(unreal.SkyLightComponent)
sky.set_mobility(unreal.ComponentMobility.MOVABLE);sky.set_editor_property('source_type',unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP);sky.set_editor_property('cubemap',unreal.load_asset('/Engine/MapTemplates/Sky/DaylightAmbientCubemap'));sky.set_editor_property('intensity',.55)
camera('IvyMacro',(-70,-130,150),(-35,0,160),46)
camera('CanopyHero',(60,-420,178),(-15,0,175),49)
back_mesh=unreal.load_asset(base+'/SM_StudioBackdrop')
if not back_mesh:
 back_mesh,error=unreal.LivingVinesSupportBaker.create_proxy_mesh([unreal.Vector(*p) for p in [(-350,1,-10),(350,1,-10),(-350,1,420),(350,1,420)]],[unreal.IntVector(0,1,2),unreal.IntVector(1,3,2)],base+'/SM_StudioBackdrop');assert back_mesh,error
back=spawn(unreal.StaticMeshActor,(0,0,0),'CanopyBackdrop');back.static_mesh_component.set_static_mesh(back_mesh);back.static_mesh_component.set_material(0,stone);back.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION);back.set_actor_hidden_in_game(True)
spawn(unreal.LivingVinesExampleInput,(0,0,0),'MouseControls')
deadline=time.monotonic()+120;handle=None;unreal.EditorPythonScripting.set_keep_python_script_alive(True)
def finish(delta):
 if all(not a.is_garden_generating() for a in fields):
  unreal.unregister_slate_post_tick_callback(handle)
  try:
   assert levels.save_current_level()
   assert unreal.EditorLoadingAndSavingUtils.save_map(world,base+'/LV_IvyCourtyard')
   # SaveMap writes the requested package but does not change the active editor
   # map filename. Explicitly load the copy before changing and saving it.
   assert levels.load_level(base+'/LV_IvyCourtyard')
   for a in actors.get_all_level_actors():
    if isinstance(a,unreal.LivingVineField):a.get_editor_property('static_support').set_material(0,stone)
    if 'CanopyBackdrop' in [str(t) for t in a.tags]:a.set_actor_hidden_in_game(False)
    if isinstance(a,unreal.CameraActor):a.set_editor_property('auto_activate_for_player',unreal.AutoReceiveInput.PLAYER0 if 'CanopyHero' in [str(t) for t in a.tags] else unreal.AutoReceiveInput.DISABLED)
   assert levels.save_current_level()
   assert levels.load_level(path)
   for a in actors.get_all_level_actors():
    if isinstance(a,unreal.LivingVineField):assert a.get_editor_property('static_support').get_material(0)==neutral
    if 'CanopyBackdrop' in [str(t) for t in a.tags]:assert a.get_editor_property('hidden')
   unreal.log('IVY_CANOPY_ASSETS_PASS')
  finally:unreal.EditorPythonScripting.set_keep_python_script_alive(False)
 elif time.monotonic()>deadline:
  unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('IVY_CANOPY_ASSETS_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
