import unreal,json,math
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Diagnostics/CrazyIvy/LV_CrazyIvyScene')
rows=[]
for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
 if not isinstance(a,unreal.StaticMeshActor):continue
 c=a.get_component_by_class(unreal.StaticMeshComponent);m=c.static_mesh
 if not m:continue
 b=m.get_bounds();p=a.get_actor_location();s=a.get_actor_scale3d();o,e=a.get_actor_bounds(False)
 row=dict(label=a.get_actor_label(),mesh=m.get_path_name(),location=[p.x,p.y,p.z],scale=[s.x,s.y,s.z],mesh_extent=[b.box_extent.x,b.box_extent.y,b.box_extent.z],world_origin=[o.x,o.y,o.z],world_extent=[e.x,e.y,e.z],sections=m.get_num_sections(0))
 if any(x in a.get_actor_label() for x in ['wall_large','halo','house_small']):
  v,t,n,uv,tang=unreal.ProceduralMeshLibrary.get_section_from_static_mesh(m,0,0)
  longest=max((v[t[i+j]]-v[t[i+(j+1)%3]]).length() for i in range(0,len(t),3) for j in range(3))
  row['source_triangles']=len(t)//3;row['longest_edge_cm']=longest
  dots=[]
  for i in range(0,len(t),3):
   a,b,c=[v[t[i+j]] for j in range(3)];ab=b-a;ac=c-a
   g=(ab.y*ac.z-ab.z*ac.y,ab.z*ac.x-ab.x*ac.z,ab.x*ac.y-ab.y*ac.x)
   ns=[sum(getattr(n[t[i+j]],k) for j in range(3))/3 for k in ['x','y','z']]
   denom=math.sqrt(sum(x*x for x in g)*sum(x*x for x in ns))
   if denom>1e-12:dots.append(sum(x*y for x,y in zip(g,ns))/denom)
  row['render_normal_dot_geometric_cross']={'min':min(dots),'max':max(dots),'mean':sum(dots)/len(dots),'negative':sum(x<0 for x in dots),'count':len(dots)}
  row['uniform_sampling_face_budgets']={str(s):(len(t)//3)*4**max(0,math.ceil(math.log2(longest/s))) for s in [30,60,120,240,480]}
 rows.append(row)
json.dump(rows,open(unreal.Paths.project_saved_dir()+'IvyAssetIsolation/scene-meshes.json','w'),indent=2)
unreal.log('CRAZY_SCENE_INSPECT_PASS')
