import os
exec(open(os.path.join(os.path.dirname(__file__),'fix_stem_index.py'),encoding='utf-8').read())
import unreal
# Use the established asset-authoring helpers; no runtime material is modified.
import os
prefix=open(os.path.join(os.path.dirname(__file__),'create_plant_quality.py'),encoding='utf-8').read().split('import time,random,json,os')[0]
exec(prefix)
tdir='/LivingVines/Art/Textures/'
lib=unreal.EditorAssetLibrary
def component(m,x,c):
 n=node(m,unreal.MaterialExpressionComponentMask,r=c=='r',g=c=='g',b=c=='b',a=c=='a');link(x,'',n,'');return n
def custom(m,code,inputs,outtype=unreal.CustomMaterialOutputType.CMOT_FLOAT3):
 c=node(m,unreal.MaterialExpressionCustom,code=code,output_type=outtype,inputs=[custom_input(x) for x in inputs])
 for key,value in inputs.items():link(value,'',c,key)
 return c
stem=material('M_LV_BakedStem');stem.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED)
d=tex(stem,tdir+'T_Bark_D');n=tex(stem,tdir+'T_Bark_N',True);out(mul(stem,d,color(stem,.55,.46,.35),'RGB'),'',unreal.MaterialProperty.MP_BASE_COLOR);out(n,'RGB',unreal.MaterialProperty.MP_NORMAL);out(const(stem,.68),'',unreal.MaterialProperty.MP_ROUGHNESS);out(const(stem,1),'',unreal.MaterialProperty.MP_OPACITY_MASK);stem.set_editor_property('opacity_mask_clip_value',.001);save(stem)
leaf=material('M_LV_BakedLeaf');leaf.set_editor_property('blend_mode',unreal.BlendMode.BLEND_OPAQUE);leaf.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE);leaf.set_editor_property('tangent_space_normal',False)
uv=node(leaf,unreal.MaterialExpressionTextureCoordinate);pose=node(leaf,unreal.MaterialExpressionTextureCoordinate,coordinate_index=1);axisxy=node(leaf,unreal.MaterialExpressionTextureCoordinate,coordinate_index=2);axiszhue=node(leaf,unreal.MaterialExpressionTextureCoordinate,coordinate_index=3);vc=node(leaf,unreal.MaterialExpressionVertexColor);age=component(leaf,pose,'g');hue=component(leaf,axiszhue,'g')
normal=node(leaf,unreal.MaterialExpressionVertexNormalWS)
axis=custom(leaf,'return float3(XY,ZH.x);',{'XY':axisxy,'ZH':axiszhue});worldaxis=node(leaf,unreal.MaterialExpressionTransform,transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD);link(axis,'',worldaxis,'')
fold=custom(leaf,'float angle=(1-smoothstep(0,1,saturate(Pose.y)))*1.25*sign(Pose.x);float3 axis=normalize(X);float c=cos(angle),s=sin(angle);return normalize(N*c+cross(axis,N)*s+axis*dot(axis,N)*(1-c));',{'Pose':pose,'N':normal,'X':worldaxis})
sign=node(leaf,unreal.MaterialExpressionTwoSidedSign);out(mul(leaf,fold,sign),'',unreal.MaterialProperty.MP_NORMAL)
code='float2 p=float2(UV.x,(UV.y-.5)*2);float mid=exp(-abs(p.y)*85);float v=pow(saturate(cos((abs(p.y)*.8-p.x*.65)*47)),26);float fine=sin(UV.x*287+sin(UV.y*135)*.8)*sin(UV.y*213)*.015;float blot=.04*sin(UV.x*37+UV.y*19)+fine;float3 mature=lerp(float3(.045,.13,.016),float3(.085,.23,.032),Hue);float3 young=float3(.14,.29,.065);float3 c=lerp(young,mature,smoothstep(.15,1,Open));return c*(.82+blot+mid*.28+v*.12);'
c=custom(leaf,code,{'UV':uv,'Open':age,'Hue':hue});out(c,'',unreal.MaterialProperty.MP_BASE_COLOR);out(mul(leaf,c,const(leaf,.65)),'',unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
r=custom(leaf,'return .59+.15*abs(UV.y-.5)+.04*sin(UV.x*51)*sin(UV.y*43);',{'UV':uv},unreal.CustomMaterialOutputType.CMOT_FLOAT1);out(r,'',unreal.MaterialProperty.MP_ROUGHNESS);out(const(leaf,.18),'',unreal.MaterialProperty.MP_SPECULAR);out(const(leaf,1),'',unreal.MaterialProperty.MP_OPACITY_MASK);leaf.set_editor_property('opacity_mask_clip_value',.001);save(leaf)
unreal.log('LIVING_BAKE_MATERIALS_PASS')
