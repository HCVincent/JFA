"""Five photographed leaf silhouettes plus a small curved young variant."""
import unreal,os,json
source=open(os.path.join(os.path.dirname(__file__),'create_ivy_foliage.py'),encoding='utf-8').read().split("leaf=leaf_material(")[0]
profiles=json.load(open(os.path.join(os.path.dirname(__file__),'data','ivy-leaf-profiles.json')))
atlas_profiles=profiles+[dict(profiles[4],variant=5,name='young',blade_length=6.4)]
xs=','.join(str(p['base'][0]) for p in atlas_profiles)
ys=','.join(str(p['base'][1]) for p in atlas_profiles)
lens=','.join(str(p['base'][1]-p['tip_y']) for p in atlas_profiles)
atlas_code='int i=clamp((int)floor(max(0,UV.y)*.5),0,5);float v=UV.y-i*2;float xs[6]={'+xs+'};float ys[6]={'+ys+'};float lens[6]={'+lens+'};return float2(xs[i]+(v-.5)*2*lens[i],ys[i]-(UV.x*1.24-.24)*lens[i])/4096;'
source=source.replace("return float2(1575+(UV.y-.5)*1394,808-(UV.x*(1+4.5/15.5)-4.5/15.5)*697)/4096;",atlas_code)
source=source.replace('D*(.87+.3*Hue)','lerp(D,dot(D,float3(.2126,.7152,.0722)).xxx,.12)*(.58+.08*Hue)')
source=source.replace('float3(1.28,1.15,.78)','float3(1.05,1.02,.88)')
source=source.replace('TL*.52','TL*.38').replace('R*.83','clamp(.5+R*.35,.5,.85)').replace('const(m,.24)','const(m,.18)')
source=source.replace('float3(-Map.y,Map.x,Map.z)','normalize(float3(-Map.y*.42,Map.x*.42,Map.z))')
exec(source)
leaf=leaf_material('M_LV_CanopyLeaf',False)
baked_leaf=leaf_material('M_LV_CanopyBakedLeaf',True)
for p in atlas_profiles:
 path='/LivingVines/Art/Meshes/SM_NaturalIvyCanopy_'+p['name']+'_V1'
 mesh=unreal.load_asset(path)
 if not mesh:
  mesh,error=unreal.LivingVinesPlantAssets.create_canopy_leaf(p['variant'],unreal.Vector2D(*p['base']),p['tip_y'],p['min_y'],p['max_y'],[unreal.Vector2D(*s) for s in p['sections']],p['blade_length'],path,leaf)
  assert mesh,error
 assert mesh.get_num_lods()==3
unreal.log('CANOPY_LEAF_ASSETS_PASS')
