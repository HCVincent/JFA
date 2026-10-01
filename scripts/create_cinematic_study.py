import unreal, math, time, json, os
assets=unreal.EditorAssetLibrary
tools=unreal.AssetToolsHelpers.get_asset_tools()
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
base='/LivingVines/Examples/CinematicStudy'
baker=unreal.LivingVinesSupportBaker
def mesh(name,v,t):
    a=unreal.load_asset(base+'/'+name)
    if not a:
        a,error=baker.create_proxy_mesh([unreal.Vector(*p) for p in v],[unreal.IntVector(*f) for f in t],base+'/'+name)
        assert a,error
    d=unreal.load_asset(base+'/SD_'+name[3:])
    if not d:
        d,error=baker.bake_static_mesh(a,30,True,base+'/SD_'+name[3:]);assert d,error
    return a,d
def strip(points):
    v=[];t=[]
    for x,y in points:v.extend([(x,y,0),(x,y,440)])
    for i in range(len(points)-1):
        a=i*2;t.extend([(a,a+2,a+1),(a+2,a+3,a+1)])
    return v,t
v,t=strip([(-200,0),(-90,0),(20,0),(130,0),(200,0),(200,100),(200,200)])
corner=mesh('SM_Corner',v,t)
# Wall opening is actually absent geometry. Glass is a separate actor, never
# silently added to the support graph. Its obstacle behaviour remains M3 work.
v=[];t=[];xs=[-220,-65,65,220];zs=[0,145,290,440]
for z in zs:
    for x in xs:v.append((x,0,z))
for j in range(3):
    for i in range(3):
        if i==1 and j==1:continue
        a=j*4+i;t.extend([(a,a+1,a+4),(a+1,a+5,a+4)])
window=mesh('SM_WindowWall',v,t)
v=[];t=[];nr=24;nz=12
for j in range(nz+1):
    z=440*j/nz;r=85-15*j/nz
    for i in range(nr):
        a=2*math.pi*i/nr;v.append((r*math.cos(a),r*math.sin(a),z))
for j in range(nz):
    for i in range(nr):
        b=(i+1)%nr;t.extend([(j*nr+i,j*nr+b,(j+1)*nr+i),(j*nr+b,(j+1)*nr+b,(j+1)*nr+i)])
cylinder=mesh('SM_Cylinder',v,t)
# One continuous pillar / curved intrados / pillar strip, extending in Y.
path=[(-180,0),(-180,100),(-180,220)]
for i in range(1,17):
    a=math.pi-math.pi*i/16;path.append((180*math.cos(a),220+180*math.sin(a)))
path.extend([(180,100),(180,0)])
v=[];t=[]
for x,z in path:v.extend([(x,-40,z),(x,120,z)])
for i in range(len(path)-1):
    a=i*2;t.extend([(a,a+1,a+2),(a+1,a+3,a+2)])
arch=mesh('SM_ArchSoffit',v,t)
def preset(name,mode):
    p=unreal.load_asset(base+'/'+name)
    if not p:
        factory=unreal.DataAssetFactory();factory.set_editor_property('data_asset_class',unreal.LivingVineArtPreset)
        p=tools.create_asset(name,base,unreal.LivingVineArtPreset,factory)
    for key,value in {'skeleton_mode':mode,'main_length':650.0,'side_length':170.0,'twig_length':80.0,'stem_radius':1.25,'branch_density':1.1,'leaf_density':0.0,'internode_length':4.0,'direction_weight':0.055,'meander':0.45,'preferred_direction':unreal.Vector(.28,0,1)}.items():p.set_editor_property(key,value)
    p.set_editor_property('description','M0 bare-stem diagnostic; not final natural ivy.')
    assert assets.save_loaded_asset(p);return p
legacy=preset('DA_LegacyBare',unreal.LivingVineSkeletonMode.LEGACY)
continuous=preset('DA_ContinuousBare',unreal.LivingVineSkeletonMode.CONTINUOUS_SURFACE_STUDY)
# Neutral matte material makes stem silhouettes and contact easy to read.
def material(name,color,roughness):
    m=unreal.load_asset(base+'/'+name)
    if not m:m=tools.create_asset(name,base,unreal.Material,unreal.MaterialFactoryNew())
    lib=unreal.MaterialEditingLibrary
    lib.delete_all_material_expressions(m)
    col=lib.create_material_expression(m,unreal.MaterialExpressionConstant3Vector,-250,0);col.set_editor_property('constant',unreal.LinearColor(*color,1));lib.connect_material_property(col,'',unreal.MaterialProperty.MP_BASE_COLOR)
    r=lib.create_material_expression(m,unreal.MaterialExpressionConstant,-250,100);r.set_editor_property('r',roughness);lib.connect_material_property(r,'',unreal.MaterialProperty.MP_ROUGHNESS)
    m.set_editor_property('two_sided',True);lib.recompile_material(m);assert assets.save_loaded_asset(m);return m
neutral=material('M_Neutral',(0.45,0.47,0.48),.86)
glass=material('M_GlassObstacle',(0.025,0.12,0.16),.18)
map_path=base+'/LV_CinematicStudy'
if assets.does_asset_exist(map_path):
    assert levels.load_level(map_path)
    for a in actors.get_all_level_actors():
        if not isinstance(a,(unreal.WorldSettings,unreal.Brush)):actors.destroy_actor(a)
else:assert levels.new_level(map_path)
world=unreal.EditorLevelLibrary.get_editor_world();world.get_world_settings().set_editor_property('default_game_mode',unreal.LivingVinesExampleGameMode)
def spawn(cls,pos,label,rot=(0,0,0)):
    a=actors.spawn_actor_from_class(cls,unreal.Vector(*pos),unreal.Rotator(pitch=rot[0],yaw=rot[1],roll=rot[2]));a.set_actor_label(label);a.tags=[label];return a
cls=unreal.load_class(None,'/LivingVines/Blueprints/BP_LivingVineField.BP_LivingVineField_C')
fields=[];fixtures=[('Corner',corner,(-60,0,12)),('Window',window,(-160,0,12)),('Cylinder',cylinder,(0,-84,12)),('Arch',arch,(-180,0,12))]
for index,(label,(m,d),root) in enumerate(fixtures):
    for row,p in enumerate([legacy,continuous]):
        a=spawn(cls,(-750+index*500,row*3000,0),label+('Legacy' if row==0 else 'Continuous'))
        for key,value in {'support_data':d,'art_preset':p,'art_seed':317,'random_seed':317,'plant_development':True,'stem_material':unreal.load_asset('/LivingVines/Materials/M_LV_BotanicalStem'),'leaf_material':unreal.load_asset('/LivingVines/Materials/M_LV_BotanicalLeaf'),'initial_plant_locations':[unreal.Vector(*root)],'keep_cleared':True,'root_limit':1}.items():a.set_editor_property(key,value)
        a.get_editor_property('static_support').set_material(0,neutral);a.preview_garden();fields.append(a)
        if label=='Window':
            g=spawn(unreal.StaticMeshActor,(-750+index*500,-2+row*3000,217.5),'IndependentGlass'+str(row));g.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'));g.set_actor_scale3d(unreal.Vector(1.3,.04,1.45));g.static_mesh_component.set_material(0,glass)
for row in range(2):
    cam=spawn(unreal.CameraActor,(0,-1850+row*3000,470),'Gallery'+str(row),(-6,90,0));c=cam.get_component_by_class(unreal.CameraComponent);c.set_editor_property('field_of_view',62)
    pp=c.get_editor_property('post_process_settings');pp.set_editor_property('override_auto_exposure_min_brightness',True);pp.set_editor_property('override_auto_exposure_max_brightness',True);pp.set_editor_property('auto_exposure_min_brightness',1.0);pp.set_editor_property('auto_exposure_max_brightness',1.0);pp.set_editor_property('override_bloom_intensity',True);pp.set_editor_property('bloom_intensity',0.0);pp.set_editor_property('override_motion_blur_amount',True);pp.set_editor_property('motion_blur_amount',0.0);c.set_editor_property('post_process_settings',pp)
    if row==1:cam.set_editor_property('auto_activate_for_player',unreal.AutoReceiveInput.PLAYER0)
    for index,(label,_,_) in enumerate(fixtures):
        spawn(unreal.CameraActor,(-750+index*500,-760+row*3000,245),label+'Front'+str(row),(0,90,0)).get_component_by_class(unreal.CameraComponent).set_editor_property('field_of_view',62)
        spawn(unreal.CameraActor,(-750+index*500-520,-540+row*3000,270),label+'Side'+str(row),(-2,46,0)).get_component_by_class(unreal.CameraComponent).set_editor_property('field_of_view',64)
for label,rot,power in [('Key',(-42,-35,0),5),('Fill',(-35,145,0),2.5)]:
    a=spawn(unreal.DirectionalLight,(0,0,800),label,rot);c=a.get_component_by_class(unreal.DirectionalLightComponent);c.set_mobility(unreal.ComponentMobility.MOVABLE);c.set_editor_property('intensity',power);c.set_light_color(unreal.LinearColor(1,1,1,1))
    if label=='Fill':c.set_editor_property('cast_shadows',False)
floor=spawn(unreal.StaticMeshActor,(0,1500,-22),'Floor');floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'));floor.set_actor_scale3d(unreal.Vector(28,70,.4));floor.static_mesh_component.set_material(0,neutral)
spawn(unreal.LivingVinesExampleInput,(0,0,0),'MouseControls')
deadline=time.monotonic()+120;handle=None
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
def finish(delta):
    if all(not a.is_garden_generating() for a in fields):
        unreal.unregister_slate_post_tick_callback(handle);assert levels.save_current_level()
        data={'map':map_path,'seed':317,'resolution':[1920,1080],'units':'cm','quality':'fixed project settings; neutral matte/bloom0/exposure1','fields':[{'name':a.get_actor_label(),'support_nodes':a.support_data.active_nodes,'roots':1,'leaves':0} for a in fields]}
        out=os.path.join(unreal.Paths.project_saved_dir(),'CinematicStudy');os.makedirs(out,exist_ok=True)
        with open(os.path.join(out,'fixtures.json'),'w',encoding='utf8') as f:json.dump(data,f,indent=2)
        unreal.log('CINEMATIC_STUDY_ASSETS_PASS');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>deadline:
        unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('CINEMATIC_STUDY_ASSETS_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
