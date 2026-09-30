import unreal, math, time, json
assets=unreal.EditorAssetLibrary
baker=unreal.LivingVinesSupportBaker
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
base='/LivingVines/Examples/Support'
def mesh_asset(name,vertices,triangles):
    path=base+'/'+name
    m=unreal.load_asset(path)
    if not m:
        m,error=baker.create_proxy_mesh(vertices,triangles,path)
        assert m,error
    return m
def bake(name,mesh):
    path=base+'/'+name
    d=unreal.load_asset(path)
    if not d:
        started=time.monotonic()
        d,error=baker.bake_static_mesh(mesh,24,True,path)
        assert d,error
        unreal.log('SUPPORT_BAKE_SECONDS '+name+' '+str(time.monotonic()-started))
    assert d.active_nodes>0 and d.source_mesh==mesh
    return d
# Curved wall and a closed, tapered trunk are ordinary static meshes, not analytic atlas charts.
v=[];t=[];nx=16;nz=18
for z in range(nz+1):
    height=z*420/nz
    for x in range(nx+1):
        px=(x/nx-.5)*360
        v.append(unreal.Vector(px,24*math.cos(px/180*math.pi)+18*math.sin(height/420*math.pi*2),height))
for z in range(nz):
    for x in range(nx):
        a=z*(nx+1)+x;b=a+1;c=a+nx+1;d=c+1
        t.extend([unreal.IntVector(a,b,c),unreal.IntVector(b,d,c)])
wall=mesh_asset('SM_CurvedWall',v,t);dw=bake('SD_CurvedWall',wall)
v=[];t=[];ns=24;nz=18
for z in range(nz+1):
    h=z*420/nz;r=92*(1-.23*z/nz)
    for a in range(ns):
        ang=a*math.pi*2/ns
        v.append(unreal.Vector(r*math.cos(ang)+h*.08,r*math.sin(ang),h))
for z in range(nz):
    for a in range(ns):
        b=(a+1)%ns
        t.extend([unreal.IntVector(z*ns+a,z*ns+b,(z+1)*ns+a),unreal.IntVector(z*ns+b,(z+1)*ns+b,(z+1)*ns+a)])
trunk=mesh_asset('SM_TaperedTrunk',v,t);dt=bake('SD_TaperedTrunk',trunk)
# Verify actual imported engine static-mesh baking as well as authored proxies.
engine_path=base+'/SD_EngineCube'
if not unreal.load_asset(engine_path):
    d,error=baker.bake_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'),24,True,engine_path)
    assert d,error
# Existing destinations are protected by the authoring API.
d,error=baker.bake_static_mesh(wall,24,True,base+'/SD_CurvedWall')
assert not d and error
if assets.does_asset_exist('/LivingVines/Examples/LV_Support'):
    assert sub.load_level('/LivingVines/Examples/LV_Support')
    for old in actors.get_all_level_actors():
        if not isinstance(old,(unreal.WorldSettings,unreal.Brush)):actors.destroy_actor(old)
else:assert sub.new_level('/LivingVines/Examples/LV_Support')
world=unreal.EditorLevelLibrary.get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode',unreal.LivingVinesExampleGameMode)
cls=unreal.load_class(None,'/LivingVines/Blueprints/BP_LivingVineField.BP_LivingVineField_C')
def spawn(cls,pos,label,rot=(0,0,0)):
    a=actors.spawn_actor_from_class(cls,unreal.Vector(*pos),unreal.Rotator(pitch=rot[0],yaw=rot[1],roll=rot[2]));a.set_actor_label(label);return a
fields=[]
for label,pos,yaw,scale,data in [('AreaA',(-225,0,0),0,1,dw),('AreaB',(250,45,0),-18,.9,dt)]:
    a=spawn(cls,pos,label,(0,yaw,0));a.tags=[label];a.set_actor_scale3d(unreal.Vector(scale,scale,scale));a.set_editor_property('support_data',data);a.preview_garden();fields.append(a)
    a.get_editor_property('static_support').set_material(0,unreal.load_asset('/LivingVines/Materials/M_LV_Support'))
helper=spawn(unreal.LivingVinesSupportAuthoring,(0,0,0),'Editor only - bake your own support')
helper.set_editor_property('source_mesh',wall);helper.set_editor_property('target_field',fields[0]);helper.set_editor_property('asset_path','/Game/Vines/Support_New')
spawn(unreal.LivingVinesExampleInput,(0,0,0),'Mouse controls')
cam=spawn(unreal.CameraActor,(0,-1280,650),'Support camera',(-17,90,0));cam.set_editor_property('auto_activate_for_player',unreal.AutoReceiveInput.PLAYER0);cam.get_component_by_class(unreal.CameraComponent).set_editor_property('field_of_view',48)
for label,rot,power,col in [('Key',(-45,-40,0),6,(1,.84,.63)),('Fill',(-35,135,0),4,(.7,.85,1))]:
    a=spawn(unreal.DirectionalLight,(0,0,800),label,rot);l=a.get_component_by_class(unreal.DirectionalLightComponent);l.set_mobility(unreal.ComponentMobility.MOVABLE);l.set_editor_property('intensity',power);l.set_light_color(unreal.LinearColor(*col,1))
    if label=='Fill':l.set_editor_property('cast_shadows',False)
floor=spawn(unreal.StaticMeshActor,(0,0,-18),'Studio floor');floor.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'));floor.set_actor_scale3d(unreal.Vector(12,7,.3));floor.static_mesh_component.set_material(0,unreal.load_asset('/LivingVines/Materials/M_LV_Support'))
handle=None;deadline=time.monotonic()+120
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
def finish(delta):
    if all(sum(c.get_instance_count() for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent))>0 for a in fields):
        unreal.unregister_slate_post_tick_callback(handle);assert sub.save_current_level()
        unreal.log('LIVING_SUPPORT_ASSETS_PASS wall_nodes='+str(dw.active_nodes)+' trunk_nodes='+str(dt.active_nodes))
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>deadline:
        unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('LIVING_SUPPORT_ASSETS_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
