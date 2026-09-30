import unreal, math
assets=unreal.AssetToolsHelpers.get_asset_tools()
mel=unreal.MaterialEditingLibrary
def material(name):
    m=unreal.load_asset('/LivingVines/Materials/'+name)
    if not m:m=assets.create_asset(name,'/LivingVines/Materials',unreal.Material,unreal.MaterialFactoryNew())
    unreal.LivingVinesPlantAssets.reset_material_graph(m)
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
        i=uv
    code='float u=(Index+0.5)/8192.0; return Texture2DSampleLevel(PlantState,PlantStateSampler,float2(frac(u),(floor(u)+0.5)/8.0),0);' if leaf else 'return Texture2DSampleLevel(PlantState,PlantStateSampler,LivingStemStateUV(Index),0);'
    s=node(m,unreal.MaterialExpressionCustom,code=code,output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    if not leaf:s.set_editor_property('include_file_paths',['/JFA/VineStemIndex.ush'])
    s.set_editor_property('inputs',[custom_input('PlantState'),custom_input('Index')]);link(t,'',s,'PlantState');link(i,'',s,'Index');return s


import time,random,json,os
lib=unreal.EditorAssetLibrary
tdir='/LivingVines/Art/Textures/'
def dup(src,name):
    path=tdir+name
    a=unreal.load_asset(path)
    if not a:a=lib.duplicate_asset(src,path)
    assert a,src
    assert lib.save_loaded_asset(a)
    return a
bd=dup('/Game/Megascans/Surfaces/Juniper_Branch_Bark_vgkibcamw/T_Juniper_Branch_Bark_vgkibcamw_4K_D','T_Bark_D')
bn=dup('/Game/Megascans/Surfaces/Juniper_Branch_Bark_vgkibcamw/T_Juniper_Branch_Bark_vgkibcamw_4K_N','T_Bark_N')
fd=dup('/Game/Megascans/Surfaces/Rocky_Forest_Floor_vl0gaiso/T_Rocky_Forest_Floor_vl0gaiso_2K_D','T_Floor_D')
fn=dup('/Game/Megascans/Surfaces/Rocky_Forest_Floor_vl0gaiso/T_Rocky_Forest_Floor_vl0gaiso_2K_N','T_Floor_N')
def component(m,x,c):
 n=node(m,unreal.MaterialExpressionComponentMask,r=c=='r',g=c=='g',b=c=='b',a=c=='a');link(x,'',n,'');return n
def custom(m,code,inputs,outtype=unreal.CustomMaterialOutputType.CMOT_FLOAT3,include=False):
 c=node(m,unreal.MaterialExpressionCustom,code=code,output_type=outtype,inputs=[custom_input(x) for x in inputs])
 if include:c.set_editor_property('include_file_paths',['/JFA/VineLeafPose.ush'])
 for key,value in inputs.items():link(value,'',c,key)
 return c
def param(m,name,value):return node(m,unreal.MaterialExpressionScalarParameter,parameter_name=name,default_value=value)
def instance_pos(m,p):
 n=node(m,unreal.MaterialExpressionTransformPosition,transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE,transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD);link(p,'',n,'');return n
stem=material('M_LV_BotanicalStem');stem.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED);stem.set_editor_property('opacity_mask_clip_value',.001)
st=state(stem,False);life=component(stem,st,'r');out(life,'',unreal.MaterialProperty.MP_OPACITY_MASK)
d=tex(stem,tdir+'T_Bark_D');n=tex(stem,tdir+'T_Bark_N',True);out(mul(stem,d,color(stem,.55,.46,.35),'RGB'),'',unreal.MaterialProperty.MP_BASE_COLOR)
out(n,'RGB',unreal.MaterialProperty.MP_NORMAL);out(const(stem,.68),'',unreal.MaterialProperty.MP_ROUGHNESS)
norm=node(stem,unreal.MaterialExpressionVertexNormalWS);uv2=node(stem,unreal.MaterialExpressionTextureCoordinate,coordinate_index=2);rad=component(stem,uv2,'r');scale=param(stem,'FieldScale',1)
w=custom(stem,'return N*Radius*Scale*(smoothstep(0,1,Life)-1);',{'N':norm,'Radius':rad,'Scale':scale,'Life':life});out(w,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET);save(stem)
leaf=material('M_LV_BotanicalLeaf');leaf.set_editor_property('used_with_instanced_static_meshes',True);leaf.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED);leaf.set_editor_property('opacity_mask_clip_value',.001);leaf.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE);leaf.set_editor_property('tangent_space_normal',False)
st=state(leaf,True);life=component(leaf,st,'r');age=component(leaf,st,'a');out(life,'',unreal.MaterialProperty.MP_OPACITY_MASK)
uv=node(leaf,unreal.MaterialExpressionTextureCoordinate);world=node(leaf,unreal.MaterialExpressionWorldPosition)
local=node(leaf,unreal.MaterialExpressionTransformPosition,transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE);link(world,'',local,'')
pivot=instance_pos(leaf,color(leaf,0,0,0))
axes=[]
for v in [(1,0,0),(0,1,0),(0,0,1)]:
 a=instance_pos(leaf,color(leaf,*v));subn=node(leaf,unreal.MaterialExpressionSubtract);link(a,'',subn,'A');link(pivot,'',subn,'B');axes.append(subn)
timep=param(leaf,'SimulationTime',0);wind=param(leaf,'Wind',.35)
code='float phase=dot(Pivot,float3(.071,.053,.043));float3 q=LivingLeafPosition(P,UV,Open,Life,Time,Wind,phase);float3 d=q-P;return X*d.x+Y*d.y+Z*d.z;'
w=custom(leaf,code,{'Pivot':pivot,'P':local,'UV':uv,'Open':age,'Life':life,'Time':timep,'Wind':wind,'X':axes[0],'Y':axes[1],'Z':axes[2]},include=True);out(w,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
normal=node(leaf,unreal.MaterialExpressionVertexNormalWS)
def interp(expr):
 n=node(leaf,unreal.MaterialExpressionVertexInterpolator);link(expr,'',n,'');return n
code='float angle=(1-smoothstep(0,1,saturate(Open)))*1.25*sign(P.y);float3 axis=normalize(X);float c=cos(angle),s=sin(angle);return normalize(N*c+cross(axis,N)*s+axis*dot(axis,N)*(1-c));'
n=custom(leaf,code,{'P':interp(local),'N':normal,'Open':interp(age),'X':interp(axes[0])});two_side=node(leaf,unreal.MaterialExpressionTwoSidedSign);out(mul(leaf,n,two_side),'',unreal.MaterialProperty.MP_NORMAL)
code='float2 p=float2(UV.x,(UV.y-.5)*2);float mid=exp(-abs(p.y)*85);float v=pow(saturate(cos((abs(p.y)*.8-p.x*.65)*47)),26);float fine=sin(UV.x*287+sin(UV.y*135)*.8)*sin(UV.y*213)*.015;float blot=.04*sin(UV.x*37+UV.y*19)+fine;float hue=frac(sin(dot(Pivot,float3(.037,.043,.031)))*137.31);float3 mature=lerp(float3(.045,.13,.016),float3(.085,.23,.032),hue);float3 young=float3(.14,.29,.065);float3 c=lerp(young,mature,smoothstep(.15,1,Open));return c*(.82+blot+mid*.28+v*.12);'
c=custom(leaf,code,{'UV':uv,'Open':age,'Pivot':interp(pivot)});out(c,'',unreal.MaterialProperty.MP_BASE_COLOR);out(mul(leaf,c,const(leaf,.65)),'',unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
r=custom(leaf,'return .59+.15*abs(UV.y-.5)+.04*sin(UV.x*51)*sin(UV.y*43);',{'UV':uv},unreal.CustomMaterialOutputType.CMOT_FLOAT1);out(r,'',unreal.MaterialProperty.MP_ROUGHNESS);out(const(leaf,.18),'',unreal.MaterialProperty.MP_SPECULAR);save(leaf)
rdir='/Game/Megascans/3D_Assets/Mossy_Forest_Rock_vimrfjsaw/';fdir='/Game/Megascans/3D_Plants/Silvery_Glade_Fern_xf5lebcqx/'
for src,name in [(rdir+'T_Mossy_Forest_Rock_vimrfjsaw_4K_D','T_Rock_D'),(rdir+'T_Mossy_Forest_Rock_vimrfjsaw_4K_N','T_Rock_N')]:dup(src,name)
wall=material('M_LV_AgedStone');uv=node(wall,unreal.MaterialExpressionTextureCoordinate);d=tex(wall,tdir+'T_Floor_D');n=tex(wall,tdir+'T_Floor_N',True)
c=custom(wall,'float row=floor(UV.y*5);float2 p=frac(float2(UV.x*2.6+fmod(row,2)*.5,UV.y*5));float e=min(min(p.x,1-p.x),min(p.y,1-p.y));float h=frac(sin(row*53+floor(UV.x*2.6+fmod(row,2)*.5)*17)*831.3);float mortar=smoothstep(.006,.023,e);float grain=dot(D,float3(.299,.587,.114));return lerp(float3(.026,.03,.023),float3(.2,.23,.19),mortar)*(.65+grain*.7)*(.88+h*.22);',{'UV':uv,'D':d});out(c,'',unreal.MaterialProperty.MP_BASE_COLOR);normal_soft=custom(wall,'return normalize(float3(N.xy*.35,N.z+.65));',{'N':n});out(normal_soft,'',unreal.MaterialProperty.MP_NORMAL);out(const(wall,.84),'',unreal.MaterialProperty.MP_ROUGHNESS);save(wall)
bark=material('M_LV_TreeBark');out(tex(bark,tdir+'T_Bark_D'),'RGB',unreal.MaterialProperty.MP_BASE_COLOR);out(tex(bark,tdir+'T_Bark_N',True),'RGB',unreal.MaterialProperty.MP_NORMAL);out(const(bark,.8),'',unreal.MaterialProperty.MP_ROUGHNESS);save(bark)
floor=material('M_LV_ForestFloor');du=tex(floor,tdir+'T_Floor_D');nu=tex(floor,tdir+'T_Floor_N',True);fu=node(floor,unreal.MaterialExpressionTextureCoordinate,u_tiling=24.0,v_tiling=24.0);link(fu,'',du,'UVs');link(fu,'',nu,'UVs');out(mul(floor,du,color(floor,.22,.28,.18),'RGB'),'',unreal.MaterialProperty.MP_BASE_COLOR);out(nu,'RGB',unreal.MaterialProperty.MP_NORMAL);out(const(floor,.8),'',unreal.MaterialProperty.MP_ROUGHNESS);save(floor)
meshes=[]
for lobed,name in [(True,'SM_IvyLeaf'),(False,'SM_CordateLeaf')]:
 path='/LivingVines/Art/Meshes/'+name;m=unreal.load_asset(path)
 if not m:
  m,error=unreal.LivingVinesPlantAssets.create_leaf(lobed,path,leaf);assert m,error
 meshes.append(m)
error=unreal.LivingVinesPlantAssets.create_cinematic_blueprint();assert not error,error
bp=unreal.load_asset('/LivingVines/Blueprints/BP_LivingVineCinematic');cls=unreal.load_class(None,'/LivingVines/Blueprints/BP_LivingVineCinematic.BP_LivingVineCinematic_C');default=unreal.get_default_object(cls)
for k,v in [('plant_development',True),('cinematic',True),('leaf_scale_multiplier',1.0),('stem_material',stem),('leaf_material',leaf),('leaf_mesh',meshes[0]),('leaf_mesh_b',meshes[1]),('wall_material',wall),('bark_material',bark),('leaf_unfold_seconds',2.8),('leaf_wind_amplitude',.35)]:default.set_editor_property(k,v)
unreal.BlueprintEditorLibrary.compile_blueprint(bp);assert lib.save_loaded_asset(bp)
unreal.log('LIVING_QUALITY_MATERIALS_PASS')

# Selected visual geometry is duplicated, and every material slot is rebound to plugin assets.
rdir='/Game/Megascans/3D_Assets/Mossy_Forest_Rock_vimrfjsaw/'
fdir='/Game/Megascans/3D_Plants/Silvery_Glade_Fern_xf5lebcqx/'
for src,name in [(rdir+'T_Mossy_Forest_Rock_vimrfjsaw_4K_D','T_Rock_D'),(rdir+'T_Mossy_Forest_Rock_vimrfjsaw_4K_N','T_Rock_N'),(fdir+'T_Silvery_Glade_Fern_xf5lebcqx_4K_D','T_Fern_D'),(fdir+'T_Silvery_Glade_Fern_xf5lebcqx_4K_N','T_Fern_N')]:dup(src,name)
rockmat=material('M_LV_MossyRock');out(tex(rockmat,tdir+'T_Rock_D'),'RGB',unreal.MaterialProperty.MP_BASE_COLOR);out(tex(rockmat,tdir+'T_Rock_N',True),'RGB',unreal.MaterialProperty.MP_NORMAL);out(const(rockmat,.83),'',unreal.MaterialProperty.MP_ROUGHNESS);save(rockmat)
dup(fdir+'T_SilveryGladeFern_xf5lebcqx_4K_ART','T_Fern_ART')
fernmat=material('M_LV_Fern');fernmat.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED);fernmat.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
d=tex(fernmat,tdir+'T_Fern_D');out(mul(fernmat,d,color(fernmat,.66,.77,.46),'RGB'),'',unreal.MaterialProperty.MP_BASE_COLOR);fm=tex(fernmat,tdir+'T_Fern_ART');fm.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_MASKS);out(fm,'R',unreal.MaterialProperty.MP_OPACITY_MASK);out(tex(fernmat,tdir+'T_Fern_N',True),'RGB',unreal.MaterialProperty.MP_NORMAL);out(mul(fernmat,d,const(fernmat,.3),'RGB'),'',unreal.MaterialProperty.MP_SUBSURFACE_COLOR);out(const(fernmat,.58),'',unreal.MaterialProperty.MP_ROUGHNESS);save(fernmat)
def geometry(src,name,mat):
 path='/LivingVines/Art/Meshes/'+name;m=unreal.load_asset(path)
 if not m:m=lib.duplicate_asset(src,path)
 assert m
 for i in range(len(m.get_editor_property('static_materials'))):m.set_material(i,mat)
 assert lib.save_loaded_asset(m);return m
rock=geometry(rdir+'S_Mossy_Forest_Rock_vimrfjsaw_lod0_Var1','SM_MossyRock',rockmat)
fern=geometry(fdir+'S_Silvery_Glade_Fern_xf5lebcqx_Var2_lod0','SM_Fern',fernmat)
# Distinct presets preserve the technical examples and their saved art assets.
def preset(name,values):
 path='/LivingVines/Art/Presets/'+name;a=unreal.load_asset(path)
 if not a:
  fac=unreal.DataAssetFactory();fac.set_editor_property('data_asset_class',unreal.LivingVineArtPreset);a=assets.create_asset(name,'/LivingVines/Art/Presets',unreal.LivingVineArtPreset,fac)
 for k,v in values.items():a.set_editor_property(k,v)
 assert lib.save_loaded_asset(a);return a
ivy=preset('DA_IvyLush',{'description':'Lobed climbing ivy with dense alternating leaves and delayed side buds.','main_length':1050.0,'side_length':310.0,'twig_length':150.0,'stem_radius':1.65,'branch_density':1.85,'leaf_spacing':8.0,'leaf_density':2.0,'leaf_scale':1.15,'meander':.18,'bud_delay':.6})
cordate=preset('DA_CordateWrap',{'description':'Small cordate leaves climbing and wrapping an older trunk.','main_length':950.0,'side_length':260.0,'twig_length':140.0,'stem_radius':1.15,'branch_density':1.5,'leaf_spacing':11.0,'leaf_density':1.5,'leaf_scale':.87,'preferred_direction':unreal.Vector(.8,0,.8),'direction_weight':.6,'meander':.22,'bud_delay':.8})
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actor_sub=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
map_path='/LivingVines/Examples/LV_BotanicalStudy'
if lib.does_asset_exist(map_path):
 assert sub.load_level(map_path)
 for a in actor_sub.get_all_level_actors():
  if not isinstance(a,(unreal.WorldSettings,unreal.Brush)):actor_sub.destroy_actor(a)
else:assert sub.new_level(map_path)
world=unreal.EditorLevelLibrary.get_editor_world();world.get_world_settings().set_editor_property('default_game_mode',unreal.LivingVinesExampleGameMode)
def spawn(cls,pos,label,rot=None):
 a=actor_sub.spawn_actor_from_class(cls,unreal.Vector(*pos),rot or unreal.Rotator());a.set_actor_label(label);return a
def static(mesh,pos,scale,label,mat=None,rot=None):
 a=spawn(unreal.StaticMeshActor,pos,label,rot);a.static_mesh_component.set_static_mesh(mesh);a.set_actor_scale3d(unreal.Vector(*scale));a.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
 if mat:a.static_mesh_component.set_material(0,mat)
 return a
def trunk_point(angle,h):
 u=h/560;r=78*(1-.22*u)+28*math.exp(-h/65)+4*math.sin(angle*5+h*.013)+3*math.sin(angle*11+h*.025)
 return unreal.Vector(r*math.cos(angle)+h*.08+6*math.sin(h*.009),r*math.sin(angle)+3*math.sin(h*.013),h)
path='/LivingVines/Art/Meshes/SM_WoodlandTrunk';trunk=unreal.load_asset(path)
if not trunk:
 v=[];uvs=[];tri=[];ns=64;nz=36
 for z in range(nz+1):
  h=z/nz*560
  for j in range(ns+1):v.append(trunk_point(j/ns*2*math.pi,h));uvs.append(unreal.Vector2D(j/ns*6,h/150))
 for z in range(nz):
  for j in range(ns):
   a=z*(ns+1)+j;b=a+1;c=a+ns+1;d=c+1;tri.extend([unreal.IntVector(a,b,c),unreal.IntVector(b,d,c)])
 trunk,error=unreal.LivingVinesPlantAssets.create_art_mesh(v,tri,uvs,bark,path);assert trunk,error
path='/LivingVines/Art/Support/SD_WoodlandTrunk';trunk_data=unreal.load_asset(path)
if not trunk_data:
 trunk_data,error=unreal.LivingVinesSupportBaker.bake_static_mesh(trunk,24,True,path);assert trunk_data,error
fields=[]
for label,pos,support,pre in [('AreaA',(125,0,0),'SD_CurvedWall',ivy),('AreaB',(-220,-70,0),'SD_TaperedTrunk',cordate)]:
 a=spawn(cls,pos,label);a.tags=[label];a.set_editor_property('support_data',trunk_data if label=='AreaB' else unreal.load_asset('/LivingVines/Examples/Support/'+support));a.set_editor_property('art_preset',pre)
 if label=='AreaA':a.set_editor_property('leaf_mesh_b',meshes[0]);points=[unreal.Vector(x,24*math.cos(x/180*math.pi)+18*math.sin(6/420*math.pi*2),6) for x in [-105,10,105]]
 else:a.set_editor_property('leaf_mesh',meshes[1]);a.set_editor_property('leaf_mesh_b',meshes[1]);points=[trunk_point(a*math.pi/180,h) for a,h in [(-35,10),(-90,15),(-145,10)]]
 a.set_editor_property('initial_plant_locations',points);fields.append(a);assert a.apply_art_direction()
 a.get_editor_property('static_support').set_material(0,wall if label=='AreaA' else bark)
spawn(unreal.LivingVinesExampleInput,(0,0,0),'Plant and clear mouse controls')
# A dark opening provides negative space for the climbing branches and spatial art guides.
g=unreal.LivingVineGuide();g.set_editor_property('kind',unreal.LivingVineGuideKind.EXCLUSION);g.set_editor_property('center',unreal.Vector(95,0,238));g.set_editor_property('half_extent',unreal.Vector(36,55,38));g.set_editor_property('blend_distance',0);fields[0].set_editor_property('local_guides',[g]);assert fields[0].apply_art_direction()
cube=unreal.load_asset('/Engine/BasicShapes/Cube')
static(cube,(0,250,-14),(24,24,.23),'Forest floor',floor)
static(cube,(125,24,403),(4.1,.7,.14),'Aged capstone',wall)
static(cube,(220,39,235),(.6,.5,.6),'Inset opening',wall)
rng=random.Random(1729)
for i in range(42):
 x=rng.uniform(-900,900);y=rng.uniform(-20,760)
 if -360<x<330 and y<210:continue
 sc=rng.uniform(1.1,4.5);static(rock,(x,y,-12),(sc,sc*.9,sc*.85),'Mossy rock %02d'%i,rot=unreal.Rotator(yaw=rng.uniform(0,360)))
for i in range(110):
 x=rng.uniform(-700,700);y=rng.uniform(-160,850)
 if -110<x<280 and y<140:continue
 sc=rng.uniform(1.9,3.7);static(fern,(x,y,-2),(sc,sc,sc),'Fern %03d'%i,rot=unreal.Rotator(yaw=rng.uniform(0,360)))
for i in range(64):
 x=rng.uniform(-1200,1200);y=rng.uniform(500,2100);sc=rng.uniform(.42,.85)
 static(trunk,(x,y,-5),(sc,sc,sc*3.2),'Background woodland %d'%i,bark,unreal.Rotator(yaw=rng.uniform(0,360)))
for i,(x,y,sc) in enumerate([(600,-520,1.6),(160,-420,1.5),(500,-280,1.7),(-40,-300,1.5),(730,-390,1.4),(-200,-190,1.1)]):
 static(fern,(x,y,-3),(sc*2,sc*2,sc*2),'Foreground fern %d'%i,rot=unreal.Rotator(yaw=rng.uniform(0,360)))
for i in range(160):
 x=rng.uniform(-1200,1100);y=rng.uniform(430,1800);sc=rng.uniform(2.2,4.5)
 static(fern,(x,y,-2),(sc,sc,sc*1.2),'Deep woodland fern %d'%i,rot=unreal.Rotator(yaw=rng.uniform(0,360)))
for i in range(36):
 x=rng.uniform(-1100,1000);y=rng.uniform(350,1800);sc=rng.uniform(2.2,4.1)
 static(rock,(x,y,-12),(sc,sc,sc*.7),'Deep woodland rock %d'%i,rot=unreal.Rotator(yaw=rng.uniform(0,360)))
# Camera composition: foreground ferns, ivy wall/trunk in midground, receding trunks and mist.
cam=spawn(unreal.CineCameraActor,(620,-980,385),'Botanical study wide');cam.tags=['QualityWide'];cam.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(cam.get_actor_location(),unreal.Vector(30,0,200)),False)
cam.set_editor_property('auto_activate_for_player',unreal.AutoReceiveInput.PLAYER0);cc=cam.get_cine_camera_component();cc.set_editor_property('filmback',unreal.CameraFilmbackSettings(sensor_width=36.0,sensor_height=20.25));cc.set_editor_property('current_focal_length',35.0);cc.set_editor_property('current_aperture',5.6)
focus=cc.get_editor_property('focus_settings');focus.set_editor_property('focus_method',unreal.CameraFocusMethod.MANUAL);focus.set_editor_property('manual_focus_distance',1160.0);cc.set_editor_property('focus_settings',focus)
pp=cc.get_editor_property('post_process_settings')
for k,v in [('override_dynamic_global_illumination_method',True),('dynamic_global_illumination_method',unreal.DynamicGlobalIlluminationMethod.LUMEN),('override_reflection_method',True),('reflection_method',unreal.ReflectionMethod.LUMEN),('override_lumen_scene_lighting_quality',True),('lumen_scene_lighting_quality',2.0),('override_lumen_final_gather_quality',True),('lumen_final_gather_quality',2.0),('override_bloom_intensity',True),('bloom_intensity',.13),('override_vignette_intensity',True),('vignette_intensity',.22),('override_auto_exposure_bias',True),('auto_exposure_bias',-.35)]:pp.set_editor_property(k,v)
cc.set_editor_property('post_process_settings',pp)
macro=spawn(unreal.CameraActor,(100,-120,100),'Botanical macro');macro.tags=['QualityMacro'];macro.get_component_by_class(unreal.CameraComponent).set_editor_property('field_of_view',38)
sky=spawn(unreal.SkyLight,(0,0,500),'Cool ambient');sl=sky.get_component_by_class(unreal.SkyLightComponent);sl.set_mobility(unreal.ComponentMobility.MOVABLE);sl.set_editor_property('source_type',unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP);sl.set_editor_property('cubemap',unreal.load_asset('/Engine/MapTemplates/Sky/DaylightAmbientCubemap'));sl.set_editor_property('intensity',.85);sl.set_light_color(unreal.LinearColor(.59,.73,.83,1))
for label,rot,power,col in [('Warm shafts',unreal.Rotator(pitch=-33,yaw=34),4.0,(1,.76,.48)),('Soft blue rim',unreal.Rotator(pitch=-20,yaw=140),2.0,(.69,.81,1))]:
 a=spawn(unreal.DirectionalLight,(0,0,800),label,rot);l=a.get_component_by_class(unreal.DirectionalLightComponent);l.set_mobility(unreal.ComponentMobility.MOVABLE);l.set_editor_property('intensity',power);l.set_light_color(unreal.LinearColor(*col,1))
 if label=='Soft blue rim':l.set_editor_property('cast_shadows',False)
fog=spawn(unreal.ExponentialHeightFog,(0,300,-80),'Woodland atmospheric depth');fc=fog.get_component_by_class(unreal.ExponentialHeightFogComponent);fc.set_editor_property('fog_density',.014);fc.set_editor_property('fog_height_falloff',.28);fc.set_editor_property('enable_volumetric_fog',True);fc.set_editor_property('fog_inscattering_luminance',unreal.LinearColor(.025,.045,.034,1))
# Reject any accidental dependency on the old project's /Game resources.
opts=unreal.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True)
reg=unreal.AssetRegistryHelpers.get_asset_registry();checked=set();todo=[unreal.Name(map_path)]
while todo:
 path=str(todo.pop())
 if path in checked:continue
 checked.add(path)
 for dep in reg.get_dependencies(unreal.Name(path),opts):
  dp=str(dep)
  assert not dp.startswith('/Game/'),('Unexpected project dependency',path,dp)
  if dp.startswith('/LivingVines/'):todo.append(dep)
handle=None;deadline=time.monotonic()+120
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
def finish(delta):
 if all(sum(c.get_instance_count() for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent))>0 for a in fields):
  unreal.unregister_slate_post_tick_callback(handle);assert sub.save_current_level();unreal.log('LIVING_QUALITY_ASSETS_PASS dependencies='+str(len(checked)));unreal.EditorPythonScripting.set_keep_python_script_alive(False)
 elif time.monotonic()>deadline:
  unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('LIVING_QUALITY_ASSETS_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
