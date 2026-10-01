import unreal,json,os
out={'meshes':[],'materials':[]}
for i in range(1,9):
 p='/CrazyIvy/Statics/Meshes/Leaves/leaf%02d'%i;m=unreal.load_asset(p);assert m,p
 b=m.get_bounds()
 row=dict(path=p,lods=m.get_num_lods(),origin=[b.origin.x,b.origin.y,b.origin.z],extent=[b.box_extent.x,b.box_extent.y,b.box_extent.z],materials=[str(s.material_interface.get_path_name()) if s.material_interface else None for s in m.get_editor_property('static_materials')])
 v,t,n,uv,tan=unreal.ProceduralMeshLibrary.get_section_from_static_mesh(m,0,0)
 row['vertices']=[[p.x,p.y,p.z] for p in v];row['normals']=[[p.x,p.y,p.z] for p in n];row['uv']=[[p.x,p.y] for p in uv];row['triangles']=list(t)
 out['meshes'].append(row)
for name in ['MI_ivy_HederaHelix_leaf_adult_NoWind','MI_ivy_HederaHelix_leaf_young_NoWind','MI_ivy_bark_tile_01']:
 p='/CrazyIvy/Statics/Materials/foliage/'+name;m=unreal.load_asset(p);assert m,p
 row={'path':p,'parent':m.get_editor_property('parent').get_path_name(),'textures':{},'scalars':{},'vectors':{}}
 for field in ['texture','scalar','vector']:
  for v in m.get_editor_property(field+'_parameter_values'):
   x=v.parameter_value;row[{'texture':'textures','scalar':'scalars','vector':'vectors'}[field]][str(v.parameter_info.name)]=x.get_path_name() if field=='texture' and x else str(x)
 out['materials'].append(row)
os.makedirs(unreal.Paths.project_saved_dir()+'IvyAssetIsolation',exist_ok=True)
json.dump(out,open(unreal.Paths.project_saved_dir()+'IvyAssetIsolation/assets.json','w'),indent=2)
for name in ['T_ivy_helix_BaseColor','T_ivy_efeu1_BaseColor','_Alpha']:
 t=unreal.AssetExportTask();t.object=unreal.load_asset('/CrazyIvy/Statics/Textures/'+name);t.filename=unreal.Paths.project_saved_dir()+'IvyAssetIsolation/'+name+'.png';t.automated=True;t.prompt=False;t.exporter=unreal.TextureExporterPNG();assert unreal.Exporter.run_asset_export_task(t),name
unreal.log('CRAZY_ASSET_INSPECTION_PASS')
