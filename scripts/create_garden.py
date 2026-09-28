import unreal, math
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
assets=unreal.AssetToolsHelpers.get_asset_tools()
mel=unreal.MaterialEditingLibrary
leaf_tex='/Game/Environments/SceneRP/04Environment/PostSovietWorld/Textures/T_Vines_BC'
bark='/Game/Megascans/Surfaces/Juniper_Branch_Bark_vgkibcamw/T_Juniper_Branch_Bark_vgkibcamw_4K_'
floor='/Game/Megascans/Surfaces/Rocky_Forest_Floor_vl0gaiso/T_Rocky_Forest_Floor_vl0gaiso_2K_'
def material(name):
    m=unreal.load_asset('/Game/Art/'+name)
    if not m:m=assets.create_asset(name,'/Game/Art',unreal.Material,unreal.MaterialFactoryNew())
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
stem=material('M_LivingVine');stem.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED)
s=state(stem,False);d=tex(stem,bark+'D');n=tex(stem,bark+'N',True)
out(d,'RGB',unreal.MaterialProperty.MP_BASE_COLOR);out(n,'RGB',unreal.MaterialProperty.MP_NORMAL);out(const(stem,.55),'',unreal.MaterialProperty.MP_ROUGHNESS)
out(s,'',unreal.MaterialProperty.MP_OPACITY_MASK)
# Thin living rim, subdued mature light.
e=node(stem,unreal.MaterialExpressionCustom,code='return float3(0.05,0.55,0.32)*(0.035+0.55*pow(saturate(1-abs(Life-.38)*3),3));',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[custom_input('Life')]);link(s,'',e,'Life');out(e,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
normal=node(stem,unreal.MaterialExpressionVertexNormalWS);uv2=node(stem,unreal.MaterialExpressionTextureCoordinate,coordinate_index=2);rad=node(stem,unreal.MaterialExpressionComponentMask,r=True,g=False,b=False,a=False);link(uv2,'',rad,'')
w=node(stem,unreal.MaterialExpressionCustom,code='return N * Radius * (smoothstep(0.0,0.6,Life)-1);',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[custom_input(x) for x in ['N','Radius','Life']]);link(normal,'',w,'N');link(rad,'',w,'Radius');link(s,'',w,'Life');out(w,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET);save(stem)
leaf=material('M_LivingLeaf');leaf.set_editor_property('used_with_instanced_static_meshes',True);leaf.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED);leaf.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
s=state(leaf,True);d=tex(leaf,leaf_tex);base=mul(leaf,d,color(leaf,.58,.82,.52),'RGB');out(base,'',unreal.MaterialProperty.MP_BASE_COLOR);out(mul(leaf,base,const(leaf,.38)),'',unreal.MaterialProperty.MP_SUBSURFACE_COLOR);out(const(leaf,.5),'',unreal.MaterialProperty.MP_ROUGHNESS)
mask=mul(leaf,d,s,'A');out(mask,'',unreal.MaterialProperty.MP_OPACITY_MASK)
out(mul(leaf,base,const(leaf,.09)),'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
# Instance local origin is the attachment/petiole; vertex collapse keeps attachment fixed.
local=node(leaf,unreal.MaterialExpressionConstant3Vector,constant=unreal.LinearColor(0,0,0,0))
pivot=node(leaf,unreal.MaterialExpressionTransformPosition,transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE,transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD);link(local,'',pivot,'')
world=node(leaf,unreal.MaterialExpressionWorldPosition)
w=node(leaf,unreal.MaterialExpressionCustom,code='return (Pivot-World)*(1-smoothstep(0.12,0.85,Life));',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[custom_input(x) for x in ['Pivot','World','Life']]);link(pivot,'',w,'Pivot');link(world,'',w,'World');link(s,'',w,'Life');out(w,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET);save(leaf)
ground=material('M_ForestFloor');d=tex(ground,floor+'D');n=tex(ground,floor+'N',True);uv=node(ground,unreal.MaterialExpressionTextureCoordinate,u_tiling=6,v_tiling=4);link(uv,'',d,'UVs');link(uv,'',n,'UVs');out(mul(ground,d,color(ground,.19,.24,.19),'RGB'),'',unreal.MaterialProperty.MP_BASE_COLOR);out(mul(ground,n,color(ground,.22,.22,1),'RGB'),'',unreal.MaterialProperty.MP_NORMAL);out(const(ground,.64),'',unreal.MaterialProperty.MP_ROUGHNESS);save(ground)
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist('/Game/Maps/VineGarden'):
    assert sub.load_level('/Game/Maps/VineGarden')
    for old in unreal.EditorLevelLibrary.get_all_level_actors():
        if old.get_actor_label().startswith('Garden /'):unreal.EditorLevelLibrary.destroy_actor(old)
else:assert sub.new_level('/Game/Maps/VineGarden')
def spawn(cls,pos,rot=(0,0,0),label=''):
    a=unreal.EditorLevelLibrary.spawn_actor_from_class(cls,unreal.Vector(*pos),unreal.Rotator(pitch=rot[0],yaw=rot[1],roll=rot[2]))
    if label:a.set_actor_label(label)
    return a
field=spawn(unreal.load_class(None,'/Script/JFA.MyceliumDemo'),(0,0,0),label='Garden / GPU simulation')
field.set_editor_property('surface_material',unreal.load_asset('/Game/Materials/M_Mycelium'))
field.get_editor_property('surface').set_visibility(False)
garden=spawn(unreal.load_class(None,'/Script/LivingVinesRuntime.VineGarden'),(0,0,0),label='Garden / Continuous vines + PCG leaves')
garden.set_editor_property('stem_material',stem);garden.set_editor_property('leaf_material',leaf)
garden.set_editor_property('leaf_mesh',unreal.load_asset('/Game/Environments/SceneRP/04Environment/PostSovietWorld/Meshes/SM_VineLeaf01'))
garden.set_editor_property('leaf_mesh_b',unreal.load_asset('/Game/Environments/SceneRP/04Environment/PostSovietWorld/Meshes/SM_VineLeaf02'))
rock=unreal.load_asset('/Game/Megascans/3D_Assets/Mossy_Forest_Rock_vimrfjsaw/S_Mossy_Forest_Rock_vimrfjsaw_lod0_Var1');garden.set_editor_property('rock_mesh',rock)
# Ground is below the field plane so debug inspection remains readable.
g=spawn(unreal.StaticMeshActor,(0,0,-2),label='Garden / Wet forest floor');sm=g.static_mesh_component;sm.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'));sm.set_material(0,ground);g.set_actor_scale3d(unreal.Vector(24,20,1))
for i,(x,y,s) in enumerate([(-480,340,1.6),(440,320,1.3),(510,-325,.9),(-540,-310,.85),(-390,365,.7),(400,385,.65)]):
    a=spawn(unreal.StaticMeshActor,(x,y,9*s),(0,i*53,0),'Garden / Moss stone '+str(i));a.static_mesh_component.set_static_mesh(rock);a.set_actor_scale3d(unreal.Vector(s,s,s*.55))
cam=spawn(unreal.CameraActor,(0,-1100,1050),(-44,90,0),'Garden / Perspective camera');cam.set_editor_property('auto_activate_for_player',unreal.AutoReceiveInput.PLAYER0);cc=cam.get_component_by_class(unreal.CameraComponent);cc.set_editor_property('field_of_view',61);cc.set_editor_property('constrain_aspect_ratio',False)
for label,rot,intensity,col in [('Key',(-55,-30,0),2.0,(1,.85,.65)),('Fill',(-30,135,0),.55,(.5,.7,1)),('Rim',(-25,80,0),.85,(.65,1,.85))]:
    a=spawn(unreal.DirectionalLight,(0,0,600),rot,'Garden / '+label);l=a.get_component_by_class(unreal.DirectionalLightComponent);l.set_mobility(unreal.ComponentMobility.MOVABLE);l.set_editor_property('forward_shading_priority',1 if label=='Key' else 0);l.set_editor_property('intensity',intensity);l.set_light_color(unreal.LinearColor(*col,1));l.set_editor_property('cast_shadows',label=='Key')
unreal.log('GARDEN_CAMERA '+str(cam.get_actor_location())+' '+str(cam.get_actor_rotation())+' FORWARD '+str(cam.get_actor_forward_vector()))
garden.preview_garden()
# Allow the actual PCG scheduler to complete before saving the preview geometry.
import time
save_deadline=time.monotonic()+90
save_handle=None
def finish_scene(delta):
    parts=garden.get_components_by_class(unreal.InstancedStaticMeshComponent)
    count=sum(c.get_instance_count() for c in parts)
    if count>0:
        unreal.unregister_slate_post_tick_callback(save_handle)
        assert sub.save_current_level()
        unreal.log('VINE_GARDEN_SAVED pcg_instances='+str(count))
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    elif time.monotonic()>save_deadline:
        unreal.unregister_slate_post_tick_callback(save_handle)
        unreal.log_error('VINE_GARDEN_SAVE_FAILED PCG did not finish')
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
save_handle=unreal.register_slate_post_tick_callback(finish_scene)
