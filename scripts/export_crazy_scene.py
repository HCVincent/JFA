import unreal,json,os
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
source='/CrazyIvy/Crazy_Ivy_Demo/Maps/Crazy_Ivy_demo_01';dest='/Game/Diagnostics/CrazyIvy/LV_CrazyIvyScene'
assert levels.new_level_from_template(dest,source)
rows=[];retained=[]
for a in actors.get_all_level_actors():
 if 'IvyGenerator' not in a.get_class().get_name():
  retained.append(dict(label=a.get_actor_label(),type=a.get_class().get_name()));continue
 p=a.get_actor_location();r=a.get_actor_rotation();s=a.get_actor_scale3d()
 row=dict(label=a.get_actor_label(),location=[p.x,p.y,p.z],rotation=[r.pitch,r.yaw,r.roll],scale=[s.x,s.y,s.z],parameters={})
 for name in ['destination_mesh','ivy_size','ivy_leaf_size','leaf_density','density_multiplier','primary_weight','random_weight','gravity_weight','adhesion_weight','branching_probability','max_float_length','ivy_branch_size','max_number']:
  try:
   v=a.get_editor_property(name)
   if isinstance(v,unreal.Actor):row[name]=v.get_actor_label()
   elif isinstance(v,(bool,int,float,str)):row['parameters'][name]=v
  except:pass
 rows.append(row);assert actors.destroy_actor(a)
assert len(rows)==22,len(rows)
assert not any('IvyGenerator' in a.get_class().get_name() for a in actors.get_all_level_actors())
assert levels.save_current_level()
json.dump(dict(source=source,destination=dest,removed=rows,retained=retained),open(os.path.join(unreal.Paths.project_saved_dir(),'scene-migration.json'),'w'),indent=2)
unreal.log('CRAZY_SCENE_STRIPPED_PASS')
