"""Version material response only; keep the measured V2 petiole/atlas conventions."""
import os,unreal
folder=os.path.dirname(__file__)
kit=open(os.path.join(folder,'create_leaf_study.py'),encoding='utf-8').read().split('pool=[]')[0]
exec(open(os.path.join(folder,'climbing_leaf_source.py'),encoding='utf-8').read())
kit=climbing_source(kit)
kit=kit.replace("'M_LV_ClimbingLeaf'","'M_LV_ContactLeaf'").replace("'M_LV_ClimbingBakedLeaf'","'M_LV_ContactBakedLeaf'")
kit=kit.replace('float3 mature=D*lerp(float3(.89,.98,.87),float3(1.13,1.05,.83),Hue);',
 'float3 mature=D*lerp(float3(.53,.66,.46),float3(.82,.76,.43),Hue);')
kit=kit.replace('float3 young=D*float3(1.18,1.10,.82);','float3 young=D*float3(.94,.96,.58);')
kit=kit.replace('TL*.60','TL*.44')
exec(compile(kit,'contact_materials','exec'))
unreal.log('CONTACT_MATERIALS_PASS')
