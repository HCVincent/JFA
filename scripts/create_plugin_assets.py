import unreal, math
assets=unreal.AssetToolsHelpers.get_asset_tools()
mel=unreal.MaterialEditingLibrary
def material(name):
    m=unreal.load_asset('/LivingVines/Materials/'+name)
    if not m:m=assets.create_asset(name,'/LivingVines/Materials',unreal.Material,unreal.MaterialFactoryNew())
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

stem=material('M_LV_Stem');stem.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED)
s=state(stem,False);out(s,'',unreal.MaterialProperty.MP_OPACITY_MASK)
uv=node(stem,unreal.MaterialExpressionTextureCoordinate)
c=node(stem,unreal.MaterialExpressionCustom,code='float grain=0.55+0.18*sin(UV.x*113+sin(UV.y*11)*2)+0.08*sin(UV.x*241-UV.y*7);return float3(0.16,0.075,0.028)*grain;',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[custom_input('UV')]);link(uv,'',c,'UV');out(c,'',unreal.MaterialProperty.MP_BASE_COLOR);out(const(stem,.66),'',unreal.MaterialProperty.MP_ROUGHNESS)
normal=node(stem,unreal.MaterialExpressionVertexNormalWS);uv2=node(stem,unreal.MaterialExpressionTextureCoordinate,coordinate_index=2);rad=node(stem,unreal.MaterialExpressionComponentMask,r=True,g=False,b=False,a=False);link(uv2,'',rad,'')
w=node(stem,unreal.MaterialExpressionCustom,code='return N*Radius*(smoothstep(0.0,1.0,Life)-1);',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[custom_input(x) for x in ['N','Radius','Life']]);link(normal,'',w,'N');link(rad,'',w,'Radius');link(s,'',w,'Life');out(w,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET);save(stem)
leaf=material('M_LV_Leaf');leaf.set_editor_property('used_with_instanced_static_meshes',True);leaf.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED);leaf.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
s=state(leaf,True);uv=node(leaf,unreal.MaterialExpressionTextureCoordinate)
c=node(leaf,unreal.MaterialExpressionCustom,code='float2 p=UV*2-1;float vein=exp(-abs(p.y)*65)+0.25*pow(saturate(cos((abs(p.y)-p.x*.65)*38)),12);return lerp(float3(.018,.08,.012),float3(.12,.24,.035),saturate(vein+.35*(1-length(p))));',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[custom_input('UV')]);link(uv,'',c,'UV');out(c,'',unreal.MaterialProperty.MP_BASE_COLOR);out(mul(leaf,c,const(leaf,.45)),'',unreal.MaterialProperty.MP_SUBSURFACE_COLOR);out(const(leaf,.6),'',unreal.MaterialProperty.MP_ROUGHNESS)
mask=node(leaf,unreal.MaterialExpressionCustom,code='float2 p=UV*2-1;float width=.53*pow(saturate(1-p.x*p.x),.7)*(1+.06*sin(p.x*58));return step(abs(p.y),width)*Life;',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1,inputs=[custom_input('UV'),custom_input('Life')]);link(uv,'',mask,'UV');link(s,'',mask,'Life');out(mask,'',unreal.MaterialProperty.MP_OPACITY_MASK)
local=color(leaf,0,0,0);pivot=node(leaf,unreal.MaterialExpressionTransformPosition,transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE,transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD);link(local,'',pivot,'');world=node(leaf,unreal.MaterialExpressionWorldPosition)
w=node(leaf,unreal.MaterialExpressionCustom,code='return (Pivot-World)*(1-smoothstep(.12,.85,Life));',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[custom_input(x) for x in ['Pivot','World','Life']]);link(pivot,'',w,'Pivot');link(world,'',w,'World');link(s,'',w,'Life');out(w,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET);save(leaf)
wall=material('M_LV_Support');out(color(wall,.10,.135,.12),'',unreal.MaterialProperty.MP_BASE_COLOR);out(const(wall,.85),'',unreal.MaterialProperty.MP_ROUGHNESS);save(wall)
assert unreal.LivingVinesAuthoring.create_example_blueprint()
bp=unreal.load_asset('/LivingVines/Blueprints/BP_LivingVineField');cls=unreal.load_class(None,'/LivingVines/Blueprints/BP_LivingVineField.BP_LivingVineField_C');default=unreal.get_default_object(cls)
for k,v in [('stem_material',stem),('leaf_material',leaf),('leaf_mesh',unreal.load_asset('/Engine/BasicShapes/Plane')),('leaf_mesh_b',unreal.load_asset('/Engine/BasicShapes/Plane')),('wall_material',wall),('bark_material',wall),('leaf_scale_multiplier',.27),('random_seed',1729),('surface_growth',True)]:default.set_editor_property(k,v)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
assert unreal.EditorAssetLibrary.save_loaded_asset(bp)
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist('/LivingVines/Examples/LV_Example'):
    assert sub.load_level('/LivingVines/Examples/LV_Example')
    actor_sub=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for old in actor_sub.get_all_level_actors():
        if not isinstance(old,(unreal.WorldSettings,unreal.Brush)):actor_sub.destroy_actor(old)
else:assert sub.new_level('/LivingVines/Examples/LV_Example')
unreal.EditorLevelLibrary.get_editor_world().get_world_settings().set_editor_property('default_game_mode',unreal.LivingVinesExampleGameMode)
def spawn(cls,pos,label,rot=(0,0,0)):
    a=unreal.EditorLevelLibrary.spawn_actor_from_class(cls,unreal.Vector(*pos),unreal.Rotator(pitch=rot[0],yaw=rot[1],roll=rot[2]));a.set_actor_label(label);return a
for label,pos,yaw,scale in [('AreaA',(-700,0,0),0,1),('AreaB',(700,130,0),-20,.85)]:
    a=spawn(cls,pos,label,(0,yaw,0));a.tags=[label];a.set_actor_scale3d(unreal.Vector(scale,scale,scale));a.preview_garden()
spawn(unreal.LivingVinesExampleInput,(0,0,0),'Optional example controls')
cam=spawn(unreal.CameraActor,(0,-2350,1300),'Example camera',(-22,90,0));cam.set_editor_property('auto_activate_for_player',unreal.AutoReceiveInput.PLAYER0);cam.get_component_by_class(unreal.CameraComponent).set_editor_property('field_of_view',58)
for label,rot,power,col in [('Key',(-45,-40,0),5,(1,.82,.6)),('Fill',(-35,135,0),4,(.7,.85,1))]:
    a=spawn(unreal.DirectionalLight,(0,0,1000),label,rot);l=a.get_component_by_class(unreal.DirectionalLightComponent);l.set_mobility(unreal.ComponentMobility.MOVABLE);l.set_editor_property('intensity',power);l.set_light_color(unreal.LinearColor(*col,1))
    if label=='Fill':l.set_editor_property('cast_shadows',False)
# Runtime example fields start empty: editor preview illustrates the supported surfaces.
import time
deadline=time.monotonic()+120
handle=None
def finish(delta):
    fields=[a for a in unreal.EditorLevelLibrary.get_all_level_actors() if isinstance(a,unreal.LivingVineField)]
    ready=all(sum(c.get_instance_count() for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent))>0 for a in fields)
    if ready:
        unreal.unregister_slate_post_tick_callback(handle);assert sub.save_current_level();unreal.log('LIVING_VINES_ASSETS_PASS');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>deadline:
        unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('LIVING_VINES_ASSETS_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
handle=unreal.register_slate_post_tick_callback(finish)
