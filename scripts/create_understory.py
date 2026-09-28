import unreal, math
assets=unreal.AssetToolsHelpers.get_asset_tools()
mel=unreal.MaterialEditingLibrary
leaf_tex='/Game/Megascans/3D_Plants/Blackberry_vkmofctha/T_Blackberry_vkmofctha_2K_D'
bark='/Game/Megascans/Surfaces/Juniper_Branch_Bark_vgkibcamw/T_Juniper_Branch_Bark_vgkibcamw_4K_'
floor='/Game/Megascans/Surfaces/Rocky_Forest_Floor_vl0gaiso/T_Rocky_Forest_Floor_vl0gaiso_2K_'
def material(name):
    m=unreal.load_asset('/Game/Cinematic/'+name)
    if not m:m=assets.create_asset(name,'/Game/Cinematic',unreal.Material,unreal.MaterialFactoryNew())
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
stem=material('M_LivingVine');stem.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED);stem.set_editor_property('opacity_mask_clip_value',.05)
s=state(stem,False);d=tex(stem,bark+'D');n=tex(stem,bark+'N',True)
out(mul(stem,d,color(stem,.8,.7,.5),'RGB'),'',unreal.MaterialProperty.MP_BASE_COLOR);out(n,'RGB',unreal.MaterialProperty.MP_NORMAL);out(const(stem,.36),'',unreal.MaterialProperty.MP_ROUGHNESS)
out(s,'',unreal.MaterialProperty.MP_OPACITY_MASK)
# Thin living rim, subdued mature light.
e=node(stem,unreal.MaterialExpressionCustom,code='float vein=pow(saturate(sin(UV.x*18.84956+sin(UV.y*3.7)*1.8)),16);return float3(0.06,0.65,0.42)*(vein*.07*Life+0.18*pow(saturate(1-abs(Life-.38)*3),3));',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[custom_input('Life'),custom_input('UV')]);link(s,'',e,'Life');euv=node(stem,unreal.MaterialExpressionTextureCoordinate);link(euv,'',e,'UV');out(e,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
normal=node(stem,unreal.MaterialExpressionVertexNormalWS);uv2=node(stem,unreal.MaterialExpressionTextureCoordinate,coordinate_index=2);rad=node(stem,unreal.MaterialExpressionComponentMask,r=True,g=False,b=False,a=False);link(uv2,'',rad,'')
w=node(stem,unreal.MaterialExpressionCustom,code='return N * Radius * (smoothstep(0.0,1.0,Life)-1);',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[custom_input(x) for x in ['N','Radius','Life']]);link(normal,'',w,'N');link(rad,'',w,'Radius');link(s,'',w,'Life');out(w,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET);save(stem)
leaf=material('M_LivingLeaf');leaf.set_editor_property('used_with_instanced_static_meshes',True);leaf.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED);leaf.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
s=state(leaf,True);d=tex(leaf,leaf_tex);ln=tex(leaf,'/Game/Megascans/3D_Plants/Blackberry_vkmofctha/T_Blackberry_vkmofctha_2K_N',True);out(ln,'RGB',unreal.MaterialProperty.MP_NORMAL);base=mul(leaf,d,color(leaf,.48,.64,.32),'RGB');out(base,'',unreal.MaterialProperty.MP_BASE_COLOR);out(mul(leaf,base,const(leaf,.38)),'',unreal.MaterialProperty.MP_SUBSURFACE_COLOR);out(const(leaf,.52),'',unreal.MaterialProperty.MP_ROUGHNESS)
ort=tex(leaf,'/Game/Megascans/3D_Plants/Blackberry_vkmofctha/T_Blackberry_vkmofctha_2K_ART');ort.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
mask=mul(leaf,ort,s,'R');out(mask,'',unreal.MaterialProperty.MP_OPACITY_MASK)
out(mul(leaf,base,const(leaf,.018)),'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
# Instance local origin is the attachment/petiole; vertex collapse keeps attachment fixed.
local=node(leaf,unreal.MaterialExpressionConstant3Vector,constant=unreal.LinearColor(0,0,0,0))
pivot=node(leaf,unreal.MaterialExpressionTransformPosition,transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE,transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD);link(local,'',pivot,'')
world=node(leaf,unreal.MaterialExpressionWorldPosition)
w=node(leaf,unreal.MaterialExpressionCustom,code='return (Pivot-World)*(1-smoothstep(0.12,0.85,Life));',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[custom_input(x) for x in ['Pivot','World','Life']]);link(pivot,'',w,'Pivot');link(world,'',w,'World');link(s,'',w,'Life');out(w,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET);save(leaf)
ground=material('M_ForestFloor');d=tex(ground,floor+'D');n=tex(ground,floor+'N',True);uv=node(ground,unreal.MaterialExpressionTextureCoordinate,u_tiling=60,v_tiling=60);link(uv,'',d,'UVs');link(uv,'',n,'UVs');out(mul(ground,d,color(ground,.12,.16,.105),'RGB'),'',unreal.MaterialProperty.MP_BASE_COLOR);out(mul(ground,n,color(ground,.6,.6,1),'RGB'),'',unreal.MaterialProperty.MP_NORMAL);out(const(ground,.8),'',unreal.MaterialProperty.MP_ROUGHNESS);save(ground)

# Small bioluminescent caps retain the imported scanned atlas.
fungus=material('M_Fungus');fungus.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_SUBSURFACE)
mp='/Game/Environments/SceneRP/02Vegetation/Meadow_Environment_Set/Environment/Foliage/Textures/'
fd=tex(fungus,mp+'T_Tree_Stumps_BC');fn=tex(fungus,mp+'T_Tree_Stumps_N',True)
out(mul(fungus,fd,color(fungus,.74,.66,.44),'RGB'),'',unreal.MaterialProperty.MP_BASE_COLOR);out(fn,'RGB',unreal.MaterialProperty.MP_NORMAL);out(color(fungus,.4,.2,.06),'',unreal.MaterialProperty.MP_SUBSURFACE_COLOR);out(const(fungus,.38),'',unreal.MaterialProperty.MP_ROUGHNESS)
n=node(fungus,unreal.MaterialExpressionPixelNormalWS)
fe=node(fungus,unreal.MaterialExpressionCustom,code='return float3(.6,.30,.08)*(0.012+0.15*pow(saturate(1-abs(N.z)),4));',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[custom_input('N')]);link(n,'',fe,'N');out(fe,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR);save(fungus)
spore=material('M_Spores');spore.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT);out(color(spore,1.8,1.15,.42),'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
time=node(spore,unreal.MaterialExpressionTime);world=node(spore,unreal.MaterialExpressionWorldPosition)
offset=node(spore,unreal.MaterialExpressionCustom,code='return float3(sin(T*.7+P.x*.03)*3,cos(T*.6+P.y*.03)*3,sin(T*.5+P.x*.04)*7);',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[custom_input('T'),custom_input('P')]);link(time,'',offset,'T');link(world,'',offset,'P');out(offset,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET);save(spore)
import random
rng=random.Random(92173)
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
map_path='/Game/Maps/Understory'
if unreal.EditorAssetLibrary.does_asset_exist(map_path):
    assert sub.load_level(map_path)
    for old in unreal.EditorLevelLibrary.get_all_level_actors():
        if old.get_actor_label().startswith('Understory /'):unreal.EditorLevelLibrary.destroy_actor(old)
else:assert sub.new_level(map_path)
def spawn(cls,pos,rot=(0,0,0),label=''):
    a=unreal.EditorLevelLibrary.spawn_actor_from_class(cls,unreal.Vector(*pos),unreal.Rotator(pitch=rot[0],yaw=rot[1],roll=rot[2]))
    a.set_actor_label('Understory / '+label)
    return a
def aim(pos,target):
    return unreal.MathLibrary.find_look_at_rotation(unreal.Vector(*pos),unreal.Vector(*target))
def mesh(asset,pos,scale=(1,1,1),yaw=0,label='Dressing',pitch=0):
    a=spawn(unreal.StaticMeshActor,pos,(pitch,yaw,0),label)
    a.static_mesh_component.set_static_mesh(asset);a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    a.set_actor_scale3d(unreal.Vector(*scale));return a
leaf1=unreal.load_asset('/Game/Megascans/3D_Plants/Blackberry_vkmofctha/S_Blackberry_vkmofctha_Var2_lod1')
leaf2=unreal.load_asset('/Game/Megascans/3D_Plants/Blackberry_vkmofctha/S_Blackberry_vkmofctha_Var2_lod1')
rock=unreal.load_asset('/Game/Megascans/3D_Assets/Mossy_Forest_Rock_vimrfjsaw/S_Mossy_Forest_Rock_vimrfjsaw_lod0_Var1')
ledge=unreal.load_asset('/Game/Megascans/3D_Assets/Nordic_Forest_Ledge_Rock_Medium_xeumdd1/S_Nordic_Forest_Ledge_Rock_Medium_xeumdd1_lod0_Var1')
wood=unreal.load_asset('/Game/Megascans/3D_Assets/Old_Wooden_Log_wcolfdz/S_Old_Wooden_Log_wcolfdz_lod0_Var1')
fern=unreal.load_asset('/Game/Megascans/3D_Plants/Silvery_Glade_Fern_xf5lebcqx/S_Silvery_Glade_Fern_xf5lebcqx_Var2_lod0')
fern_small=unreal.load_asset('/Game/Megascans/3D_Plants/Silvery_Glade_Fern_xf5lebcqx/S_Silvery_Glade_Fern_xf5lebcqx_Var1_lod0')
moss=unreal.load_asset('/Game/Environments/SceneRP/04Environment/NordicConiferBiome/Meshes/Scatter/Moss_Clump_01/SM_Moss_Clump_01')
field=spawn(unreal.load_class(None,'/Script/JFA.MyceliumDemo'),(0,0,0),label='GPU living field')
field.set_editor_property('surface_material',unreal.load_asset('/Game/Materials/M_Mycelium'));field.get_editor_property('surface').set_visibility(False)
garden=spawn(unreal.load_class(None,'/Script/LivingVinesRuntime.VineGarden'),(0,0,0),label='Interwoven living stems / PCG leaves')
for k,v in [('cinematic',True),('stem_material',stem),('leaf_material',leaf),('leaf_mesh',leaf1),('leaf_mesh_b',leaf2),('rock_mesh',rock)]:garden.set_editor_property(k,v)
g=mesh(unreal.load_asset('/Engine/BasicShapes/Plane'),(0,0,-3),(100,100,1),label='Forest substrate');g.static_mesh_component.set_material(0,ground)
# The open living stage is framed by asymmetrical rock shelves, deadwood and layered understory.
for i,(x,y,s,yaw) in enumerate([(-590,390,1.2,-15),(220,500,1.7,12),(670,240,1.1,80),(-650,-240,.95,75),(560,-360,.7,24)]):
    mesh(rock,(x,y,-8),(s*2.8,s*2.8,s*1.8),yaw,'Moss boulder '+str(i))
for i,(x,y,z,s,yaw) in enumerate([(-120,355,45,1.65,-12),(480,370,68,1.15,62),(-575,90,32,.95,85)]):
    mesh(wood,(x,y,z),(s,s,s),yaw,'Fallen wood '+str(i))
# Vertical weathered trunks disappear into a dark background, framing the low camera.
for i,(x,y,s) in enumerate([(-760,630,3.8),(-400,820,3.1),(210,930,4.5),(700,700,3.7)]):
    mesh(wood,(x,y,360),(s,2.8,2.8),i*41,'Background trunk '+str(i),90)
# Scatter is clustered in ecology bands rather than a uniform carpet.
for i in range(100):
    a=rng.uniform(0,math.tau);r=rng.uniform(.9,1.45)
    x=600*math.cos(a)*r;y=395*math.sin(a)*r
    if y< -240 and abs(x)<350:continue
    s=rng.uniform(1.8,3.6)
    mesh(fern,(x,y,rng.uniform(-1,8)),(s,s,s*1.2),rng.uniform(0,360),'Fern canopy '+str(i))
for i in range(80):
    a=rng.uniform(0,math.tau);r=rng.uniform(.68,1.3);x=600*math.cos(a)*r;y=395*math.sin(a)*r
    s=rng.uniform(.35,.85)
    mesh(moss,(x,y,-3),(s,s,s*.9),rng.uniform(0,360),'Moss tuft '+str(i))
for i in range(28):
    x=rng.uniform(-600,600);y=rng.uniform(-360,390)
    if abs(x)<420 and abs(y)<240:continue
    s=rng.uniform(.2,.6);mesh(rock,(x,y,1),(s,s,s*.65),rng.uniform(0,360),'Scatter stone '+str(i))
# Small contact patches break up the flat substrate without blocking the growth field.
for i in range(65):
    x=rng.uniform(-480,480);y=rng.uniform(-300,320);ms=rng.uniform(.10,.28)
    mesh(moss,(x,y,-2.5),(ms,ms,ms*.7),rng.uniform(0,360),'Substrate moss '+str(i))
# Backdrop woodland clusters occupy depth behind the living patch.
for i in range(130):
    x=rng.uniform(-1150,1100);y=rng.uniform(450,1300);s=rng.uniform(2.5,5)
    mesh(fern,(x,y,0),(s,s,s*1.35),rng.uniform(0,360),'Deep woodland fern '+str(i))
for i in range(13):
    x=rng.uniform(-1250,1200);y=rng.uniform(600,1400);s=rng.uniform(1.4,2.6)
    mesh(rock,(x,y,-5),(s*3,s*3,s*2.4),rng.uniform(0,360),'Deep rock '+str(i))
# Small fern unfurlings at the lower margins provide recognizable scale.
for i in range(28):
    a=rng.uniform(0,math.tau);x=540*math.cos(a);y=330*math.sin(a)
    s=rng.uniform(2,4);mesh(fern_small,(x,y,0),(s,s,s),rng.uniform(0,360),'Unfurling '+str(i))
# A small warm fungal colony offers a focal color against the cool foliage.
fungal_mesh=unreal.load_asset('/Game/Environments/SceneRP/02Vegetation/Meadow_Environment_Set/Environment/Foliage/Meshes/SM_mushroom_01')
for group,(cx,cy) in enumerate([(-70,70),(260,130),(-330,245)]):
    for i,(dx,dy,s) in enumerate([(-45,-12,.85),(32,24,1.05),(-20,42,.7),(44,-27,.58),(-54,35,.48)]):
        a=mesh(fungal_mesh,(cx+dx,cy+dy,3),(s,s,s),rng.uniform(0,360),'Amber caps '+str(group)+' '+str(i));a.static_mesh_component.set_material(0,fungus)
# Smooth only a project-owned derivative; the migrated source stays byte-identical.
hero_path='/Game/Cinematic/SM_HeroFungus'
hero_mesh=unreal.load_asset(hero_path)
if not hero_mesh:
    hero_mesh=unreal.EditorAssetLibrary.duplicate_asset(fungal_mesh.get_path_name().split('.')[0],hero_path)
    dm=unreal.DynamicMesh()
    result=unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(fungal_mesh,dm,unreal.GeometryScriptCopyMeshFromAssetOptions(),unreal.GeometryScriptMeshReadLOD())
    unreal.log('HERO_COPY_FROM '+str(result));assert result[-1]==unreal.GeometryScriptOutcomePins.SUCCESS
    unreal.GeometryScript_MeshSubdivide.apply_pn_tessellation(dm,unreal.GeometryScriptPNTessellateOptions(),3)
    opts=unreal.GeometryScriptCopyMeshToAssetOptions();opts.enable_recompute_tangents=True
    result=unreal.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm,hero_mesh,opts,unreal.GeometryScriptMeshWriteLOD())
    unreal.log('HERO_COPY_TO '+str(result));assert result[-1]==unreal.GeometryScriptOutcomePins.SUCCESS;assert unreal.EditorAssetLibrary.save_loaded_asset(hero_mesh)
hero=mesh(hero_mesh,(-70,70,3),(1.8,1.8,1.8),-20,'Hero amber cap');hero.static_mesh_component.set_material(0,fungus)
for i in range(48):
    x=rng.uniform(-430,430);y=rng.uniform(-220,330);z=rng.uniform(45,170);s=rng.uniform(.003,.008)
    a=mesh(unreal.load_asset('/Engine/BasicShapes/Sphere'),(x,y,z),(s,s,s),label='Drifting spore '+str(i));a.static_mesh_component.set_material(0,spore);a.static_mesh_component.set_editor_property('cast_shadow',False)
# Three composed lenses: establishing, macro living roots, and passage overview.
for i,(pos,target,focal,aperture) in enumerate([((420,-600,270),(-50,70,30),42,2.8),((120,-260,140),(-70,70,58),65,2.8),((0,-1130,1120),(0,0,15),32,8)]):
    cam=spawn(unreal.CineCameraActor,pos,label='Lens '+str(i));cam.set_actor_rotation(aim(pos,target),False)
    cam.tags=['CinemaCamera'+str(i)]
    if i==0:cam.set_editor_property('auto_activate_for_player',unreal.AutoReceiveInput.PLAYER0)
    cc=cam.get_cine_camera_component();film=cc.get_editor_property('filmback');film.sensor_width=36;film.sensor_height=20.25;cc.set_editor_property('filmback',film)
    cc.set_editor_property('current_focal_length',focal);cc.set_editor_property('current_aperture',aperture);cc.set_editor_property('constrain_aspect_ratio',False)
    focus=cc.get_editor_property('focus_settings');focus.focus_method=unreal.CameraFocusMethod.MANUAL;focus.manual_focus_distance=math.dist(pos,target);cc.set_editor_property('focus_settings',focus)
    pp=cc.get_editor_property('post_process_settings')
    for k,v in [('override_dynamic_global_illumination_method',True),('dynamic_global_illumination_method',unreal.DynamicGlobalIlluminationMethod.LUMEN),('override_reflection_method',True),('reflection_method',unreal.ReflectionMethod.LUMEN),('override_lumen_scene_lighting_quality',True),('lumen_scene_lighting_quality',2.0),('override_lumen_final_gather_quality',True),('lumen_final_gather_quality',2.0),('override_bloom_intensity',True),('bloom_intensity',.35),('override_vignette_intensity',True),('vignette_intensity',.35),('override_auto_exposure_bias',True),('auto_exposure_bias',.0),('override_color_saturation',True),('color_saturation',unreal.Vector4(.86,.91,.83,1))]:pp.set_editor_property(k,v)
    cc.set_editor_property('post_process_settings',pp)
sky=spawn(unreal.SkyLight,(0,0,350),label='Canopy ambient bounce');sl=sky.get_component_by_class(unreal.SkyLightComponent);sl.set_mobility(unreal.ComponentMobility.MOVABLE);sl.set_editor_property('source_type',unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP);sl.set_editor_property('cubemap',unreal.load_asset('/Engine/MapTemplates/Sky/DaylightAmbientCubemap'));sl.set_editor_property('intensity',.6);sl.set_light_color(unreal.LinearColor(.58,.72,.8,1))
for label,rot,power,col in [('Moon fill',(-55,150,0),.5,(.28,.48,.7)),('Warm canopy',(-38,-55,0),3.5,(1,.57,.22)),('Green rim',(-20,60,0),.7,(.38,.68,.5))]:
    a=spawn(unreal.DirectionalLight,(0,0,700),rot,label);l=a.get_component_by_class(unreal.DirectionalLightComponent);l.set_mobility(unreal.ComponentMobility.MOVABLE);l.set_editor_property('intensity',power);l.set_light_color(unreal.LinearColor(*col,1));l.set_editor_property('forward_shading_priority',1 if label=='Warm canopy' else 0);l.set_editor_property('light_source_angle',8);l.set_editor_property('cast_shadows',True)
# Soft local key models leaf translucency without flattening the whole environment.
a=spawn(unreal.RectLight,(-250,-180,420),label='Softbox through canopy');a.set_actor_rotation(aim((-250,-180,420),(0,70,10)),False)
l=a.get_component_by_class(unreal.RectLightComponent);l.set_mobility(unreal.ComponentMobility.MOVABLE);l.set_editor_property('intensity',35);l.set_editor_property('attenuation_radius',1050);l.set_editor_property('source_width',250);l.set_editor_property('source_height',170);l.set_light_color(unreal.LinearColor(.58,.78,1,1));l.set_editor_property('volumetric_scattering_intensity',.25)
fog=spawn(unreal.ExponentialHeightFog,(0,0,-80),label='Forest air');fc=fog.get_component_by_class(unreal.ExponentialHeightFogComponent);fc.set_editor_property('fog_density',.006);fc.set_editor_property('fog_height_falloff',.8);fc.set_editor_property('fog_inscattering_luminance',unreal.LinearColor(.018,.033,.036,1));fc.set_editor_property('start_distance',700);fc.set_editor_property('enable_volumetric_fog',True)
garden.preview_garden()
import time
save_deadline=time.monotonic()+120
save_handle=None
def finish_scene(delta):
    count=sum(c.get_instance_count() for c in garden.get_components_by_class(unreal.InstancedStaticMeshComponent))
    if count>0:
        unreal.unregister_slate_post_tick_callback(save_handle);assert sub.save_current_level()
        unreal.log('CINEMA_SAVED pcg_instances='+str(count)+' actors='+str(len(unreal.EditorLevelLibrary.get_all_level_actors())))
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>save_deadline:
        unreal.unregister_slate_post_tick_callback(save_handle);unreal.log_error('CINEMA_SAVE_FAILED PCG timeout');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
save_handle=unreal.register_slate_post_tick_callback(finish_scene)
