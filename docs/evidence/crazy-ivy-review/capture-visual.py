import unreal,json,time,traceback,os
OUT=r'D:/UE5_Projects/CrazyIvyReview_58/Saved/Review'
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
act=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assert sub.load_level('/Game/Review/GrowthLab6')
world=unreal.EditorLevelLibrary.get_editor_world()
unreal.get_default_object(unreal.load_class(None,'/Script/UnrealEd.EditorPerformanceSettings')).set_editor_property('bThrottleCPUWhenNotForeground',False)
ivies=sorted([a for a in act.get_all_level_actors() if a.get_actor_label().startswith('Review_Ivy_')],key=lambda a:a.get_actor_label())
assert len(ivies)==2
result={'reopen':[],'images':[]}
sme=unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
for actor in act.get_all_level_actors():
 for c in actor.get_components_by_class(unreal.StaticMeshComponent):
  mesh=c.get_editor_property('static_mesh')
  if mesh and 'SM_Review_Ivy_' in mesh.get_name():
   row={'actor':actor.get_actor_label(),'mesh':mesh.get_path_name(),'verticesLOD0':mesh.get_num_vertices(0),'trianglesLOD0':mesh.get_num_triangles(0),'materials':len(mesh.get_editor_property('static_materials')),'materialPaths':[s.material_interface.get_path_name() if s.material_interface else None for s in mesh.get_editor_property('static_materials')]}
   assert row['trianglesLOD0']>0
   result['reopen'].append(row)
assert len(result['reopen'])>=2
print('RT_API',unreal.RenderingLibrary.create_render_target2d.__doc__)
print('EXPORT_API',unreal.RenderingLibrary.export_render_target.__doc__)
result['actorBounds']=[]
neutral=unreal.load_asset('/Game/Review/M_ReviewNeutral')
if not neutral:
 neutral=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_ReviewNeutral','/Game/Review',unreal.Material,unreal.MaterialFactoryNew())
 color=unreal.MaterialEditingLibrary.create_material_expression(neutral,unreal.MaterialExpressionConstant3Vector)
 color.set_editor_property('constant',unreal.LinearColor(0.025,0.025,0.025,1.0))
 unreal.MaterialEditingLibrary.connect_material_property(color,'',unreal.MaterialProperty.MP_BASE_COLOR)
 unreal.MaterialEditingLibrary.recompile_material(neutral)
 assert unreal.EditorAssetLibrary.save_loaded_asset(neutral,only_if_is_dirty=False)
for a in act.get_all_level_actors():
 if a.get_actor_label().startswith('Review_Target_'):
  for m in range(a.static_mesh_component.get_num_materials()):a.static_mesh_component.set_material(m,neutral)
for actor in act.get_all_level_actors():
 center,extent=actor.get_actor_bounds(False)
 if isinstance(actor,unreal.StaticMeshActor):result['actorBounds'].append({'label':actor.get_actor_label(),'center':[center.x,center.y,center.z],'extent':[extent.x,extent.y,extent.z]})
for actor in act.get_all_level_actors():
 if isinstance(actor,unreal.DirectionalLight):
  actor.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
  actor.light_component.set_editor_property('intensity',2.0)
  actor.set_actor_rotation(unreal.Rotator(-40,-100,0),False)
fill=act.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,500),unreal.Rotator(-20,45,0))
fill.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
fill.light_component.set_editor_property('intensity',0.3)
fill.light_component.set_editor_property('cast_shadows',False)
rt=unreal.RenderingLibrary.create_render_target2d(world,1920,1080,unreal.TextureRenderTargetFormat.RTF_RGBA8)
cap=act.spawn_actor_from_class(unreal.SceneCapture2D,unreal.Vector(-1150,-1900,1100))
cap.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(cap.get_actor_location(),unreal.Vector(450,0,220)),False)
comp=cap.get_component_by_class(unreal.SceneCaptureComponent2D)
comp.set_editor_property('texture_target',rt)
comp.set_editor_property('capture_source',unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
comp.set_editor_property('capture_every_frame',False)
comp.set_editor_property('capture_on_movement',False)
comp.set_editor_property('fov_angle',55.0)
pps=comp.get_editor_property('post_process_settings')
pps.set_editor_property('override_auto_exposure_method',True)
pps.set_editor_property('auto_exposure_method',unreal.AutoExposureMethod.AEM_MANUAL)
pps.set_editor_property('override_auto_exposure_bias',True)
pps.set_editor_property('auto_exposure_bias',0.0)
pps.set_editor_property('override_auto_exposure_apply_physical_camera_exposure',True)
pps.set_editor_property('auto_exposure_apply_physical_camera_exposure',False)
comp.set_editor_property('post_process_settings',pps)
comp.set_editor_property('post_process_blend_weight',1.0)
lamp=act.spawn_actor_from_class(unreal.PointLight,unreal.Vector(-1700,-200,350))
lamp.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
lamp.light_component.set_editor_property('intensity',1400.0)
lamp.light_component.set_editor_property('attenuation_radius',5000.0)
lamp.light_component.set_editor_property('cast_shadows',False)
shots=[('crazy-ivy-overview.png',unreal.Vector(-1150,-1900,1100),unreal.Vector(450,0,220)),('crazy-ivy-wall.png',unreal.Vector(-1780,-120,350),unreal.Vector(-1263,79,231)),('crazy-ivy-cylinder.png',unreal.Vector(585,-90,95),unreal.Vector(749,5,28))]
phase=0;index=0;start=time.time()
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
def step(dt):
 global phase,index,start
 try:
  t=time.time()-start
  if phase==0 and t>12:
   phase=1
   name,pos,target=shots[index]
   lamp.set_actor_location(pos,False,False)
   lamp.light_component.set_editor_property('intensity',1400.0*(unreal.MathLibrary.vector_distance(pos,target)/550.0)**2)
   cap.set_actor_location(pos,False,False)
   cap.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(pos,target),False)
   comp.capture_scene()
   start=time.time()
  elif phase==1 and t>4:
   phase=2
   name=shots[index][0]
   unreal.RenderingLibrary.export_render_target(world,rt,OUT,name)
   assert os.path.getsize(OUT+'/'+name)>10000
   result['images'].append(name)
   index+=1
   if index<len(shots):phase=0;start=time.time()
   else:phase=3;start=time.time()
  elif phase==3:
   phase=4
   ivy=ivies[1]
   comps=[c for c in ivy.get_components_by_class(unreal.StaticMeshComponent) if c.get_name() not in ['UHierarchicalInstancedN','UHierarchicalInstancedB'] and c.get_editor_property('static_mesh')]
   for actor in act.get_all_level_actors():
    if actor==ivy:continue
    for c in actor.get_components_by_class(unreal.StaticMeshComponent):
     mesh=c.get_editor_property('static_mesh')
     if mesh and 'SM_Review_Ivy_1' in mesh.get_name():comps.append(c)
   result['bakeInputComponents']=len(comps)
   assert len(comps)>0
   assets=[unreal.load_asset('/Game/Review/SM_BakedFinalCylinder')]
   assert assets[0]
   assert any(isinstance(a,unreal.StaticMesh) for a in assets)
   result['bakedAssets']=[a.get_path_name() for a in assets]
   for a in assets:assert unreal.EditorAssetLibrary.save_loaded_asset(a,only_if_is_dirty=False)
   act.destroy_actor(cap)
   act.destroy_actor(fill)
   act.destroy_actor(lamp)
   assert sub.save_current_level()
   with open(OUT+'/final-validation.json','w') as f:json.dump(result,f,indent=2)
   unreal.log('CRAZY_IVY_VISUAL_RENDER_PASS')
   unreal.unregister_slate_post_tick_callback(handle)
   unreal.EditorPythonScripting.set_keep_python_script_alive(False)
   unreal.SystemLibrary.quit_editor()
 except Exception:
  phase=99
  unreal.log_error(traceback.format_exc())
  with open(OUT+'/capture-error.txt','w') as f:f.write(traceback.format_exc())
  unreal.unregister_slate_post_tick_callback(handle)
  unreal.EditorPythonScripting.set_keep_python_script_alive(False)
  unreal.SystemLibrary.quit_editor()
handle=unreal.register_slate_post_tick_callback(step)
