"""Author the new M2 resources only. Older maps/materials remain checkpoints."""
import unreal,os,time
prefix=open(os.path.join(os.path.dirname(__file__),'create_plant_quality.py'),encoding='utf-8').read().split('import time,random,json,os')[0]
exec(prefix)
lib=unreal.EditorAssetLibrary
tdir='/LivingVines/Art/Textures/'
def component(m,x,c):
 texture_alpha=c=='a' and isinstance(x,unreal.MaterialExpressionTextureSample)
 n=node(m,unreal.MaterialExpressionComponentMask,r=c=='r' or texture_alpha,g=c=='g',b=c=='b',a=c=='a' and not texture_alpha);link(x,'A' if texture_alpha else '',n,'');return n
def custom(m,code,inputs,outtype=unreal.CustomMaterialOutputType.CMOT_FLOAT3,include=False):
 n=node(m,unreal.MaterialExpressionCustom,code=code,output_type=outtype,inputs=[custom_input(x) for x in inputs])
 if include:n.set_editor_property('include_file_paths',['/JFA/VineLeafPose.ush'])
 for k,v in inputs.items():link(v,'',n,k)
 return n
def param(m,name,value):return node(m,unreal.MaterialExpressionScalarParameter,parameter_name=name,default_value=value)
def instance_pos(m,p):
 n=node(m,unreal.MaterialExpressionTransformPosition,transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE,transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD);link(p,'',n,'');return n
def interp(m,p):
 n=node(m,unreal.MaterialExpressionVertexInterpolator);link(p,'',n,'');return n
def leaf_material(name,baked):
 m=material(name);m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED);m.set_editor_property('opacity_mask_clip_value',.33);m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE);m.set_editor_property('tangent_space_normal',False);m.set_editor_property('used_with_instanced_static_meshes',True)
 uv=node(m,unreal.MaterialExpressionTextureCoordinate)
 if baked:
  pose=node(m,unreal.MaterialExpressionTextureCoordinate,coordinate_index=1);xy=node(m,unreal.MaterialExpressionTextureCoordinate,coordinate_index=2);zh=node(m,unreal.MaterialExpressionTextureCoordinate,coordinate_index=3)
  age=component(m,pose,'g');py=component(m,pose,'r');hue=component(m,zh,'g');life=const(m,1)
  axis=custom(m,'return float3(XY,ZH.x);',{'XY':xy,'ZH':zh})
  x=node(m,unreal.MaterialExpressionTransform,transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD);link(axis,'',x,'')
 else:
  st=state(m,True);life=component(m,st,'r');age=component(m,st,'a')
  world=node(m,unreal.MaterialExpressionWorldPosition)
  local=node(m,unreal.MaterialExpressionTransformPosition,transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE);link(world,'',local,'')
  pivot=instance_pos(m,color(m,0,0,0));axes=[]
  for v in [(1,0,0),(0,1,0),(0,0,1)]:
   a=instance_pos(m,color(m,*v));s=node(m,unreal.MaterialExpressionSubtract);link(a,'',s,'A');link(pivot,'',s,'B');axes.append(s)
  w=custom(m,'float phase=dot(Pivot,float3(.071,.053,.043));float3 q=LivingLeafPosition(P,UV,Open,Life,Time,Wind,phase);float3 d=q-P;return X*d.x+Y*d.y+Z*d.z;',{'Pivot':pivot,'P':local,'UV':uv,'Open':age,'Life':life,'Time':param(m,'SimulationTime',0),'Wind':param(m,'Wind',.25),'X':axes[0],'Y':axes[1],'Z':axes[2]},include=True);out(w,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
  py=component(m,interp(m,local),'g');x=interp(m,axes[0]);age=interp(m,age)
  hue=custom(m,'return frac(sin(dot(Pivot,float3(.037,.043,.031)))*137.31);',{'Pivot':interp(m,pivot)},unreal.CustomMaterialOutputType.CMOT_FLOAT1)
 atlas=custom(m,'return float2(1575+(UV.y-.5)*1394,808-(UV.x*(1+4.5/15.5)-4.5/15.5)*697)/4096;',{'UV':uv},unreal.CustomMaterialOutputType.CMOT_FLOAT2)
 d=tex(m,tdir+'T_Ivy_CA');n=tex(m,tdir+'T_Ivy_N',True);orm=tex(m,tdir+'T_Ivy_AORMH');orm.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR);tl=d
 for a in [d,n,orm]:link(atlas,'',a,'UVs')
 petiole=custom(m,'return UV.y<0?1:0;',{'UV':uv},unreal.CustomMaterialOutputType.CMOT_FLOAT1)
 mask=custom(m,'return lerp(Mask,1,Petiole)*Life;',{'Mask':component(m,d,'a'),'Petiole':petiole,'Life':life},unreal.CustomMaterialOutputType.CMOT_FLOAT1);out(mask,'',unreal.MaterialProperty.MP_OPACITY_MASK)
 c=custom(m,'float old=smoothstep(.72,.98,Hue);float3 mature=D*(.87+.3*Hue)*lerp(float3(1,1,1),float3(1.07,.92,.66),old);float3 young=D*float3(1.28,1.15,.78);return lerp(lerp(young,mature,smoothstep(.15,1,Open)),float3(.065,.082,.02),Petiole);',{'D':d,'Hue':hue,'Open':age,'Petiole':petiole});out(c,'',unreal.MaterialProperty.MP_BASE_COLOR)
 sub=custom(m,'return lerp(TL*.52,float3(.02,.028,.007),Petiole);',{'TL':tl,'Petiole':petiole});out(sub,'',unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
 rough=custom(m,'return lerp(R*.83,.7,Petiole);',{'R':component(m,orm,'g'),'Petiole':petiole},unreal.CustomMaterialOutputType.CMOT_FLOAT1);out(rough,'',unreal.MaterialProperty.MP_ROUGHNESS);out(const(m,.24),'',unreal.MaterialProperty.MP_SPECULAR)
 normal=node(m,unreal.MaterialExpressionVertexNormalWS)
 nn=custom(m,'float3 tx=normalize(X-N*dot(X,N));float3 by=normalize(cross(N,tx));float3 v=lerp(float3(-Map.y,Map.x,Map.z),float3(0,0,1),Petiole);return normalize(tx*v.x+by*v.y+N*v.z);',{'X':x,'N':normal,'Map':n,'Petiole':petiole})
 fold=custom(m,'float angle=(1-smoothstep(0,1,saturate(Open)))*1.25*sign(PY);float3 axis=normalize(X);float c=cos(angle),s=sin(angle);return normalize(N*c+cross(axis,N)*s+axis*dot(axis,N)*(1-c));',{'Open':age,'PY':py,'X':x,'N':nn})
 sign=node(m,unreal.MaterialExpressionTwoSidedSign);out(mul(m,fold,sign),'',unreal.MaterialProperty.MP_NORMAL);save(m);return m
leaf=leaf_material('M_LV_NaturalIvyLeaf',False)
baked_leaf=leaf_material('M_LV_NaturalIvyBakedLeaf',True)
for baked in [False,True]:
 name='M_LV_NaturalIvyBakedStem' if baked else 'M_LV_NaturalIvyStem'
 m=material(name);m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED);m.set_editor_property('opacity_mask_clip_value',.001)
 st=node(m,unreal.MaterialExpressionTextureCoordinate,coordinate_index=1) if baked else state(m,False)
 life=const(m,1) if baked else component(m,st,'r');age=component(m,st,'g' if baked else 'a');out(life,'',unreal.MaterialProperty.MP_OPACITY_MASK)
 d=tex(m,tdir+'T_Bark_D');n=tex(m,tdir+'T_Bark_N',True);uv=node(m,unreal.MaterialExpressionTextureCoordinate,u_tiling=4.0,v_tiling=1.0)
 for a in [d,n]:link(uv,'',a,'UVs')
 c=custom(m,'return lerp(D*float3(.38,.55,.16),D*float3(.64,.58,.42),smoothstep(.12,.95,Age));',{'D':d,'Age':age});out(c,'',unreal.MaterialProperty.MP_BASE_COLOR);out(n,'RGB',unreal.MaterialProperty.MP_NORMAL)
 r=custom(m,'return lerp(.43,.72,smoothstep(.12,.95,Age));',{'Age':age},unreal.CustomMaterialOutputType.CMOT_FLOAT1);out(r,'',unreal.MaterialProperty.MP_ROUGHNESS)
 if not baked:
  uv2=node(m,unreal.MaterialExpressionTextureCoordinate,coordinate_index=2);w=custom(m,'return N*Radius*Scale*(smoothstep(0,1,Life)-1);',{'N':node(m,unreal.MaterialExpressionVertexNormalWS),'Radius':component(m,uv2,'r'),'Scale':param(m,'FieldScale',1),'Life':life});out(w,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
 save(m)
stem=unreal.load_asset('/LivingVines/Materials/M_LV_NaturalIvyStem')
meshes=[]
for young,name in [(False,'SM_NaturalIvyLeafV4'),(True,'SM_NaturalIvyYoungLeafV4')]:
 path='/LivingVines/Art/Meshes/'+name;m=unreal.load_asset(path)
 if not m:m,error=unreal.LivingVinesPlantAssets.create_ivy_leaf(young,path,leaf);assert m,error
 meshes.append(m);assert m.get_num_lods()==3
base='/LivingVines/Examples/CinematicStudy'
presets=[]
for name,values in [
 ('DA_IvySparse',dict(leaf_density=1.15,leaf_spacing=14.0,leaf_scale=1.0,cluster_strength=.9,branch_density=1.35,stem_radius=.85,outward_pitch=.65)),
 ('DA_IvyDense',dict(leaf_density=1.8,leaf_spacing=12.0,leaf_scale=1.05,cluster_strength=.88,branch_density=1.85,stem_radius=.95,outward_pitch=.8)),
 ('DA_IvyLedge',dict(leaf_density=1.75,leaf_spacing=9.0,leaf_scale=.9,cluster_strength=.8,branch_density=1.5,stem_radius=.75,outward_pitch=.9,preferred_direction=unreal.Vector(.85,0,.25)))]:
 p=unreal.load_asset(base+'/'+name)
 if not p:p=lib.duplicate_asset(base+'/DA_NaturalBare',base+'/'+name)
 p.set_editor_property('natural_foliage',True);p.set_editor_property('description',name+' attached natural ivy; free hanging reserved for M3.')
 for k,v in values.items():p.set_editor_property(k,v)
 assert lib.save_loaded_asset(p);presets.append(p)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
dst=base+'/LV_IvyFoliage'
if not lib.does_asset_exist(dst):assert levels.new_level_from_template(dst,base+'/LV_NaturalSkeleton')
else:assert levels.load_level(dst)
fields=[]
for a in actors.get_all_level_actors():
 if isinstance(a,unreal.LivingVineField):
  row=1 if a.get_actor_location().y>1500 else 0
  old=a.get_actor_label();label=next(k for k in ['Corner','Window','Cylinder','Arch'] if k in old)
  suffix='Dense' if row else ('Ledge' if label=='Arch' else 'Sparse')
  a.set_actor_label(label+suffix);a.tags=[label+suffix]
  for k,v in dict(art_preset=presets[2] if label=='Arch' and row==0 else presets[row],leaf_material=leaf,stem_material=stem,leaf_mesh=meshes[0],leaf_mesh_b=meshes[1],leaf_scale_multiplier=1.0,leaf_unfold_seconds=2.8,leaf_wind_amplitude=.25,cinematic=False,root_limit=1,keep_cleared=True).items():a.set_editor_property(k,v)
  a.preview_garden();fields.append(a)
def camera(tag,pos,target,fov):
 existing=next((a for a in actors.get_all_level_actors() if isinstance(a,unreal.CameraActor) and tag in [str(t) for t in a.tags]),None)
 a=existing or actors.spawn_actor_from_class(unreal.CameraActor,unreal.Vector(*pos));a.tags=[tag];a.set_actor_label(tag)
 a.set_actor_location(unreal.Vector(*pos),False,False);a.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(a.get_actor_location(),unreal.Vector(*target)),False);a.get_component_by_class(unreal.CameraComponent).set_editor_property('field_of_view',fov)
camera('IvyMacro',(-810,2850,100),(-810,3000,100),32)
camera('IvyBacklit',(-580,3070,100),(-800,3000,90),34)
deadline=time.monotonic()+120;handle=None;unreal.EditorPythonScripting.set_keep_python_script_alive(True)
def finish(delta):
 if all(not a.is_garden_generating() for a in fields):
  assert all(sum(c.get_instance_count() for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent))>0 for a in fields)
  unreal.unregister_slate_post_tick_callback(handle);assert levels.save_current_level()
  unreal.log('IVY_FOLIAGE_ASSETS_PASS');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
 elif time.monotonic()>deadline:
  unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('IVY_FOLIAGE_ASSETS_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
