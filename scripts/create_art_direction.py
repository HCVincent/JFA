import unreal, math, time
assets=unreal.EditorAssetLibrary
tools=unreal.AssetToolsHelpers.get_asset_tools()
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
base='/LivingVines/Art/Presets'
def preset(name,description,values):
    p=unreal.load_asset(base+'/'+name)
    if not p:
        factory=unreal.DataAssetFactory()
        factory.set_editor_property('data_asset_class',unreal.LivingVineArtPreset)
        p=tools.create_asset(name,base,unreal.LivingVineArtPreset,factory)
    assert p
    p.set_editor_property('description',description)
    for key,value in values.items():p.set_editor_property(key,value)
    assert assets.save_loaded_asset(p)
    return p
climber=preset('DA_Climber','A slender climbing leader with staggered lateral buds.',{'main_length':850.0,'side_length':290.0,'twig_length':120.0,'stem_radius':1.5,'preferred_direction':unreal.Vector(0,0,1),'direction_weight':0.35,'branch_density':1.0,'leaf_density':1.0,'leaf_spacing':12.0,'leaf_scale':1.0})
creeper=preset('DA_Creeper','A lateral, denser ivy for wrapping a support.',{'main_length':950.0,'side_length':300.0,'twig_length':160.0,'stem_radius':1.0,'preferred_direction':unreal.Vector(1,0,0.3),'direction_weight':0.75,'branch_density':1.65,'leaf_density':1.65,'leaf_spacing':10.0,'leaf_scale':0.82,'meander':0.18})
sparse=preset('DA_Sparse','An open, quiet composition with small leaves and long gaps.',{'main_length':750.0,'side_length':180.0,'twig_length':80.0,'stem_radius':0.75,'preferred_direction':unreal.Vector(-0.3,0,1),'direction_weight':0.55,'branch_density':0.4,'leaf_density':0.4,'leaf_spacing':18.0,'leaf_scale':0.75})
map_path='/LivingVines/Examples/LV_ArtDirection'
if assets.does_asset_exist(map_path):
    assert sub.load_level(map_path)
    for a in actors.get_all_level_actors():
        if not isinstance(a,(unreal.WorldSettings,unreal.Brush)):actors.destroy_actor(a)
else:assert sub.new_level(map_path)
world=unreal.EditorLevelLibrary.get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode',unreal.LivingVinesExampleGameMode)
cls=unreal.load_class(None,'/LivingVines/Blueprints/BP_LivingVineField.BP_LivingVineField_C')
def spawn(cls,pos,label,rot=(0,0,0)):
    a=actors.spawn_actor_from_class(cls,unreal.Vector(*pos),unreal.Rotator(pitch=rot[0],yaw=rot[1],roll=rot[2]));a.set_actor_label(label);return a
fields=[]
for tag,pos,yaw,scale,data,p in [('AreaA',(-450,0,0),0,1,'SD_CurvedWall',climber),('AreaB',(0,45,0),-18,0.9,'SD_TaperedTrunk',creeper),('AreaC',(450,0,0),0,1,'SD_CurvedWall',sparse)]:
    a=spawn(cls,pos,tag,(0,yaw,0));a.tags=[tag];a.set_actor_scale3d(unreal.Vector(scale,scale,scale));d=unreal.load_asset('/LivingVines/Examples/Support/'+data);assert d;a.set_editor_property('support_data',d);a.set_editor_property('art_preset',p)
    a.get_editor_property('static_support').set_material(0,unreal.load_asset('/LivingVines/Materials/M_LV_Support'))
    if tag=='AreaC':
        a.set_editor_property('initial_plant_locations',[unreal.Vector(0,24,8)])
    fields.append(a)
g=spawn(unreal.LivingVineGuideVolume,(-395,24,235),'Excluded opening - red box')
g.set_editor_property('target_field',fields[0]);g.set_editor_property('kind',unreal.LivingVineGuideKind.EXCLUSION);g.set_editor_property('half_extent',unreal.Vector(40,85,40));g.set_editor_property('blend_distance',0)
g=spawn(unreal.LivingVineGuideVolume,(0,45,140),'Direction - climb and wrap')
g.set_editor_property('target_field',fields[1]);g.set_editor_property('kind',unreal.LivingVineGuideKind.DIRECTION);g.set_editor_property('half_extent',unreal.Vector(150,150,180));g.set_editor_property('direction',unreal.Vector(0.5,0,1));g.set_editor_property('weight',1.0)
g=unreal.LivingVineGuide();g.set_editor_property('kind',unreal.LivingVineGuideKind.DENSITY);g.set_editor_property('center',unreal.Vector(0,0,320));g.set_editor_property('half_extent',unreal.Vector(160,160,120));g.set_editor_property('density_multiplier',0.45);g.set_editor_property('blend_distance',40)
fields[1].set_editor_property('local_guides',[g])
for a in fields:assert a.apply_art_direction()
spawn(unreal.LivingVinesExampleInput,(0,0,0),'Mouse controls')
cam=spawn(unreal.CameraActor,(0,-2150,780),'Art direction camera',(-15,90,0));cam.set_editor_property('auto_activate_for_player',unreal.AutoReceiveInput.PLAYER0);cam.get_component_by_class(unreal.CameraComponent).set_editor_property('field_of_view',48)
for label,rot,power,col in [('Key',(-45,-40,0),6,(1,.84,.63)),('Fill',(-35,135,0),4,(.7,.85,1))]:
    a=spawn(unreal.DirectionalLight,(0,0,800),label,rot);l=a.get_component_by_class(unreal.DirectionalLightComponent);l.set_mobility(unreal.ComponentMobility.MOVABLE);l.set_editor_property('intensity',power);l.set_light_color(unreal.LinearColor(*col,1))
    if label=='Fill':l.set_editor_property('cast_shadows',False)
floor=spawn(unreal.StaticMeshActor,(0,0,-18),'Studio floor');floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'));floor.set_actor_scale3d(unreal.Vector(17,7,.3));floor.static_mesh_component.set_material(0,unreal.load_asset('/LivingVines/Materials/M_LV_Support'))
handle=None;deadline=time.monotonic()+120
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
def finish(delta):
    if all(sum(c.get_instance_count() for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent))>0 for a in fields):
        unreal.unregister_slate_post_tick_callback(handle);assert sub.save_current_level();unreal.log('LIVING_ART_ASSETS_PASS');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>deadline:
        unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('LIVING_ART_ASSETS_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
