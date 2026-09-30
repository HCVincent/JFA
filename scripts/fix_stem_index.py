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



lib=unreal.EditorAssetLibrary
tdir='/LivingVines/Art/Textures/'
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

unreal.log('LIVING_STEM_INDEX_PASS')
