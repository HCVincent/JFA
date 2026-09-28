import unreal, math
assets=unreal.AssetToolsHelpers.get_asset_tools()
mel=unreal.MaterialEditingLibrary
leaf_tex='/Game/Megascans/3D_Plants/Blackberry_vkmofctha/T_Blackberry_vkmofctha_2K_D'
bark='/Game/Megascans/Surfaces/Juniper_Branch_Bark_vgkibcamw/T_Juniper_Branch_Bark_vgkibcamw_4K_'
floor='/Game/Megascans/Surfaces/Rocky_Forest_Floor_vl0gaiso/T_Rocky_Forest_Floor_vl0gaiso_2K_'
def material(name):
    m=unreal.load_asset('/Game/Surface/'+name)
    if not m:m=assets.create_asset(name,'/Game/Surface',unreal.Material,unreal.MaterialFactoryNew())
    # Neutralize custom expressions before disconnecting their texture inputs.
    for old in mel.get_material_expressions(m):
        if isinstance(old,unreal.MaterialExpressionCustom):
            old.set_editor_property('code','return 0;')
            old.set_editor_property('inputs',[])
    mel.delete_all_material_expressions(m)
    m.set_editor_property('two_sided',True)
    return m
def node(m,cls,**props):
    n=mel.create_material_expression(m,cls,0,0)
    for k,v in props.items():n.set_editor_property(k,v)
    return n
def link(a,ap,b,bp):assert mel.connect_material_expressions(a,ap,b,bp)
def out(n,p,prop):assert mel.connect_material_property(n,p,prop)
def const(m,v):return node(m,unreal.MaterialExpressionConstant,r=v)
def color(m,r,g,b):return node(m,unreal.MaterialExpressionConstant3Vector,constant=unreal.LinearColor(r,g,b,1))
def mul(m,a,b,ap='',bp=''):
    n=node(m,unreal.MaterialExpressionMultiply);link(a,ap,n,'A');link(b,bp,n,'B');return n
def tex(m,p,normal=False):
    n=node(m,unreal.MaterialExpressionTextureSample,texture=unreal.load_asset(p))
    if normal:n.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    return n
def save(m):
    mel.layout_material_expressions(m);mel.recompile_material(m);assert unreal.EditorAssetLibrary.save_loaded_asset(m)
def custom_input(name):
    i=unreal.CustomInput();i.set_editor_property('input_name',name);return i
def state(m,leaf):
    t=node(m,unreal.MaterialExpressionTextureObjectParameter,parameter_name='PlantState',texture=unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture'))
    if leaf:i=node(m,unreal.MaterialExpressionPerInstanceCustomData,data_index=0,const_default_value=0)
    else:
        uv=node(m,unreal.MaterialExpressionTextureCoordinate,coordinate_index=1)
        i=node(m,unreal.MaterialExpressionComponentMask,r=True,g=False,b=False,a=False);link(uv,'',i,'')
    code='float u='+('(Index+0.5)/8192.0' if leaf else 'Index')+'; return Texture2DSampleLevel(PlantState,PlantStateSampler,float2(frac(u),(floor(u)+0.5)/8.0),0).r;'
    s=node(m,unreal.MaterialExpressionCustom,code=code,output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    s.set_editor_property('inputs',[custom_input('PlantState'),custom_input('Index')]);link(t,'',s,'PlantState');link(i,'',s,'Index');return s

import random
rng=random.Random(260926)
stem=unreal.load_asset('/Game/Cinematic/M_LivingVine')
leaf=unreal.load_asset('/Game/Cinematic/M_LivingLeaf')
ground=unreal.load_asset('/Game/Cinematic/M_ForestFloor')
spore=unreal.load_asset('/Game/Cinematic/M_Spores')
stone=material('M_Rainstone')
d=tex(stone,floor+'D');n=tex(stone,floor+'N',True)
wp=node(stone,unreal.MaterialExpressionWorldPosition)
c=node(stone,unreal.MaterialExpressionCustom,code='float grain=dot(D,float3(.3,.59,.11));float2 q=float2(P.x,P.z)+float2(sin(P.z*.13)+sin(P.x*.27),sin(P.x*.11)*.8);float row=floor(q.y/53);float2 uv=float2(q.x/97+fmod(row,2)*.48,q.y/53);float2 edge=min(frac(uv),1-frac(uv));float joint=smoothstep(.008,.026,min(edge.x,edge.y)+(grain-.3)*.012);float variation=frac(sin(dot(floor(uv),float2(127.1,311.7)))*43758.5);float damp=saturate(P.z/420);float stain=.5+.25*sin(P.x*.021+sin(P.z*.017)*2)+.25*sin(P.x*.067-P.z*.006);float moss=smoothstep(.60,.82,stain)*(1-damp*.45);float3 rock=lerp(float3(.05,.063,.037),float3(.155,.145,.105),damp)*(.55+variation*.65)*(grain*1.8+.25);rock=lerp(rock,float3(.038,.065,.018)*(grain+.5),moss*.8);return lerp(float3(.018,.022,.012),rock,joint);',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[custom_input('P'),custom_input('D')])
link(wp,'',c,'P');link(d,'RGB',c,'D');out(c,'',unreal.MaterialProperty.MP_BASE_COLOR)
out(mul(stone,n,color(stone,.3,.3,1),'RGB'),'',unreal.MaterialProperty.MP_NORMAL);out(const(stone,.72),'',unreal.MaterialProperty.MP_ROUGHNESS);save(stone)
trunk=material('M_AncientBark');d=tex(trunk,bark+'D');n=tex(trunk,bark+'N',True)
out(mul(trunk,d,color(trunk,.55,.45,.32),'RGB'),'',unreal.MaterialProperty.MP_BASE_COLOR)
out(n,'RGB',unreal.MaterialProperty.MP_NORMAL);out(const(trunk,.56),'',unreal.MaterialProperty.MP_ROUGHNESS);save(trunk)
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
map_path='/Game/Maps/SurfaceGarden'
if unreal.EditorAssetLibrary.does_asset_exist(map_path):
    assert sub.load_level(map_path)
    for old in unreal.EditorLevelLibrary.get_all_level_actors():
        if old.get_actor_label().startswith('Sylva /'):unreal.EditorLevelLibrary.destroy_actor(old)
else:assert sub.new_level(map_path)
def spawn(cls,pos,rot=(0,0,0),label=''):
    a=unreal.EditorLevelLibrary.spawn_actor_from_class(cls,unreal.Vector(*pos),unreal.Rotator(pitch=rot[0],yaw=rot[1],roll=rot[2]))
    a.set_actor_label('Sylva / '+label);return a
def aim(pos,target):return unreal.MathLibrary.find_look_at_rotation(unreal.Vector(*pos),unreal.Vector(*target))
def mesh(asset,pos,scale=(1,1,1),yaw=0,label='Dressing',pitch=0):
    a=spawn(unreal.StaticMeshActor,pos,(pitch,yaw,0),label)
    a.static_mesh_component.set_static_mesh(asset);a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    a.set_actor_scale3d(unreal.Vector(*scale));return a
def load(p):
    a=unreal.load_asset(p);assert a is not None,p;return a
leaf1=load('/Game/Megascans/3D_Plants/Blackberry_vkmofctha/S_Blackberry_vkmofctha_Var2_lod1')
rock=load('/Game/Megascans/3D_Assets/Mossy_Forest_Rock_vimrfjsaw/S_Mossy_Forest_Rock_vimrfjsaw_lod0_Var1')
wood=load('/Game/Megascans/3D_Assets/Old_Wooden_Log_wcolfdz/S_Old_Wooden_Log_wcolfdz_lod0_Var1')
fern=load('/Game/Megascans/3D_Plants/Silvery_Glade_Fern_xf5lebcqx/S_Silvery_Glade_Fern_xf5lebcqx_Var2_lod0')
moss=load('/Game/Environments/SceneRP/04Environment/NordicConiferBiome/Meshes/Scatter/Moss_Clump_01/SM_Moss_Clump_01')
field=spawn(unreal.load_class(None,'/Script/JFA.MyceliumDemo'),(0,0,0),label='GPU surface field')
field.set_editor_property('surface_material',load('/Game/Materials/M_Mycelium'));field.get_editor_property('surface').set_visibility(False)
garden=spawn(unreal.load_class(None,'/Script/LivingVinesRuntime.VineGarden'),(0,0,0),label='Living wall and tree / PCG')
for k,v in [('cinematic',True),('surface_growth',True),('stem_material',stem),('leaf_material',leaf),('leaf_mesh',leaf1),('leaf_mesh_b',leaf1),('rock_mesh',rock),('wall_material',stone),('bark_material',trunk)]:garden.set_editor_property(k,v)
g=mesh(load('/Engine/BasicShapes/Plane'),(0,0,-.25),(100,100,1),label='Wet forest floor');g.static_mesh_component.set_material(0,ground)
# Rugged stone edges frame a quiet, readable wall face.
for i in range(12):
    x=-610+i*55;s=rng.uniform(.55,.85)
    mesh(rock,(x,68,490+rng.uniform(-30,30)),(s*2,s*1.1,s*.95),rng.uniform(-15,15),'Crumbling crown '+str(i))
for i in range(10):
    s=rng.uniform(.5,.8)
    mesh(rock,(-625,70,i*53-5),(s*1.4,s*1.1,s),rng.uniform(-20,20),'Broken left edge '+str(i))
for i,(x,y,sz) in enumerate([(-690,-180,1.3),(-530,-340,.9),(310,40,1.1),(370,-250,.8),(-640,180,1.5)]):
    mesh(rock,(x,y,-10),(sz*3,sz*2.4,sz*1.8),i*53,'Anchor boulder '+str(i))
for i in range(32):
    x=rng.uniform(-580,-30);s=rng.uniform(.15,.35)
    mesh(moss,(x,-220+rng.uniform(-35,25),-1),(s,s,s),rng.uniform(0,360),'Wallfoot moss '+str(i))
for i in range(26):
    x=-580+i*22;s=rng.uniform(.45,.9)
    mesh(moss,(x,40,492+rng.uniform(-5,12)),(s,s,s),rng.uniform(0,360),'Crown moss '+str(i))
for i in range(24):
    x=rng.uniform(-640,300);y=rng.uniform(150,390);s=rng.uniform(1.8,3.3)
    mesh(fern,(x,y,3),(s,s,s),rng.uniform(0,360),'Behind ruin fern '+str(i))
for i in range(26):
    x=rng.choice([rng.uniform(-820,-650),rng.uniform(270,480)]);y=rng.uniform(-350,260);s=rng.uniform(1.5,3)
    mesh(fern,(x,y,3),(s,s,s*1.2),rng.uniform(0,360),'Side fern '+str(i))
for i,(x,y) in enumerate([(-880,620),(-670,970),(410,1000),(900,980),(-1200,930)]):
    mesh(wood,(x,y,420),(4.8,3.6,3.6),i*51,'Distant woodland trunk '+str(i),90)
for i in range(75):
    x=rng.uniform(-1300,1000);y=rng.uniform(400,1500);s=rng.uniform(3,5)
    mesh(fern,(x,y,-2),(s,s,s*1.3),rng.uniform(0,360),'Woodland depth '+str(i))
for i in range(14):
    x=rng.uniform(-1150,1100);y=rng.uniform(500,1400);s=rng.uniform(1.2,2)
    mesh(rock,(x,y,-15),(s*3,s*3,s*2),rng.uniform(0,360),'Background rock '+str(i))
for i in range(22):
    s=rng.uniform(.003,.008)
    a=mesh(load('/Engine/BasicShapes/Sphere'),(rng.uniform(-550,180),rng.uniform(-240,-60),rng.uniform(100,480)),(s,s,s),label='Dust mote '+str(i))
    a.static_mesh_component.set_material(0,spore);a.static_mesh_component.set_editor_property('cast_shadow',False)
# A wooded rock bank blocks the empty horizon and gives the ruin a layered setting.
for i in range(15):
    x=-1350+i*170;s=rng.uniform(1.1,1.6)
    mesh(rock,(x,700+rng.uniform(-70,160),100),(s*7,s*5,s*7),rng.uniform(0,360),'Wooded escarpment '+str(i))
for i in range(42):
    x=rng.uniform(-1300,1100);y=rng.uniform(480,950);z=rng.uniform(210,430);s=rng.uniform(3,5)
    mesh(fern,(x,y,z),(s,s,s),rng.uniform(0,360),'High fern depth '+str(i))
# Establishing / wall attachment close-up / seam-facing tree portrait.
lenses=[((-730,-1420,660),(-200,-10,270),43,5.6),((-245,-630,320),(-320,25,260),57,4),((-380,-610,450),(85,-90,285),52,4)]
for i,(pos,target,focal,aperture) in enumerate(lenses):
    cam=spawn(unreal.CineCameraActor,pos,label='Lens '+str(i));cam.set_actor_rotation(aim(pos,target),False);cam.tags=['CinemaCamera'+str(i)]
    if i==0:cam.set_editor_property('auto_activate_for_player',unreal.AutoReceiveInput.PLAYER0)
    cc=cam.get_cine_camera_component();film=cc.get_editor_property('filmback');film.sensor_width=36;film.sensor_height=20.25;cc.set_editor_property('filmback',film)
    cc.set_editor_property('current_focal_length',focal);cc.set_editor_property('current_aperture',aperture);cc.set_editor_property('constrain_aspect_ratio',False)
    focus=cc.get_editor_property('focus_settings');focus.focus_method=unreal.CameraFocusMethod.MANUAL;focus.manual_focus_distance=math.dist(pos,target);cc.set_editor_property('focus_settings',focus)
    pp=cc.get_editor_property('post_process_settings')
    for k,v in [('override_dynamic_global_illumination_method',True),('dynamic_global_illumination_method',unreal.DynamicGlobalIlluminationMethod.LUMEN),('override_reflection_method',True),('reflection_method',unreal.ReflectionMethod.LUMEN),('override_lumen_scene_lighting_quality',True),('lumen_scene_lighting_quality',2.0),('override_lumen_final_gather_quality',True),('lumen_final_gather_quality',2.0),('override_bloom_intensity',True),('bloom_intensity',.3),('override_vignette_intensity',True),('vignette_intensity',.28),('override_auto_exposure_bias',True),('auto_exposure_bias',.0),('override_color_saturation',True),('color_saturation',unreal.Vector4(.88,.94,.84,1))]:pp.set_editor_property(k,v)
    cc.set_editor_property('post_process_settings',pp)
sky=spawn(unreal.SkyLight,(0,0,500),label='Cool woodland ambient');sl=sky.get_component_by_class(unreal.SkyLightComponent);sl.set_mobility(unreal.ComponentMobility.MOVABLE);sl.set_editor_property('source_type',unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP);sl.set_editor_property('cubemap',load('/Engine/MapTemplates/Sky/DaylightAmbientCubemap'));sl.set_editor_property('intensity',.75);sl.set_light_color(unreal.LinearColor(.52,.70,.82,1))
for label,rot,power,col in [('Amber side light',(-28,35,0),3.5,(1,.66,.34)),('Blue fill',(-48,-120,0),.65,(.31,.51,.78))]:
    a=spawn(unreal.DirectionalLight,(0,0,850),rot,label);l=a.get_component_by_class(unreal.DirectionalLightComponent);l.set_mobility(unreal.ComponentMobility.MOVABLE);l.set_editor_property('intensity',power);l.set_light_color(unreal.LinearColor(*col,1));l.set_editor_property('forward_shading_priority',1 if label=='Amber side light' else 0);l.set_editor_property('light_source_angle',5);l.set_editor_property('cast_shadows',True)
a=spawn(unreal.RectLight,(-320,-360,640),label='Soft wall light');a.set_actor_rotation(aim((-320,-360,640),(-270,30,250)),False)
l=a.get_component_by_class(unreal.RectLightComponent);l.set_mobility(unreal.ComponentMobility.MOVABLE);l.set_editor_property('intensity',65);l.set_editor_property('attenuation_radius',1400);l.set_editor_property('source_width',240);l.set_editor_property('source_height',200);l.set_light_color(unreal.LinearColor(.65,.82,1,1))
fog=spawn(unreal.ExponentialHeightFog,(0,0,-120),label='Depth haze');fc=fog.get_component_by_class(unreal.ExponentialHeightFogComponent);fc.set_editor_property('fog_density',.008);fc.set_editor_property('fog_height_falloff',.4);fc.set_editor_property('fog_inscattering_luminance',unreal.LinearColor(.026,.042,.047,1));fc.set_editor_property('start_distance',800);fc.set_editor_property('enable_volumetric_fog',True)
garden.preview_garden()
import time
save_deadline=time.monotonic()+120
save_handle=None
def finish_scene(delta):
    count=sum(c.get_instance_count() for c in garden.get_components_by_class(unreal.InstancedStaticMeshComponent))
    if count>0:
        unreal.unregister_slate_post_tick_callback(save_handle);assert sub.save_current_level()
        unreal.log('SURFACE_SAVED pcg_instances='+str(count)+' actors='+str(len(unreal.EditorLevelLibrary.get_all_level_actors())))
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>save_deadline:
        unreal.unregister_slate_post_tick_callback(save_handle);unreal.log_error('SURFACE_SAVE_FAILED PCG timeout');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
save_handle=unreal.register_slate_post_tick_callback(finish_scene)
