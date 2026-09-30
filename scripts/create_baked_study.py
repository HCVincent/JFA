import unreal,json,os
lib=unreal.EditorAssetLibrary;sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
state=json.load(open(os.path.join(os.path.dirname(__file__),'../.harness/static-bake-state.json'),encoding='utf-8'))
folder=state['snapshots']['folder']
mp='/LivingVines/Examples/LV_BakedStudy'
assert not lib.does_asset_exist(mp),'Preserve existing baked study; choose a new map instead of overwrite'
assert sub.new_level_from_template(mp,'/LivingVines/Examples/LV_BotanicalStudy')
fields=[a for a in actors.get_all_level_actors() if isinstance(a,unreal.LivingVineField)]
source=next(a for a in fields if 'AreaA' in [str(t) for t in a.tags]);support=source.get_editor_property('static_support');mesh=support.get_editor_property('static_mesh');mats=[support.get_material(i) for i in range(support.get_num_materials())]
for a in actors.get_all_level_actors():
 if isinstance(a,(unreal.LivingVineField,unreal.LivingVinesExampleInput,unreal.LivingVineGuideVolume)):actors.destroy_actor(a)
 if a.get_actor_label() in ['Aged capstone','Inset opening']:actors.destroy_actor(a)
for i,name in enumerate(['Early','Mature','Partial']):
 pos=unreal.Vector((i-1)*430,0,0)
 w=actors.spawn_actor_from_class(unreal.StaticMeshActor,pos,unreal.Rotator());w.set_actor_label('Baked '+name+' support');w.static_mesh_component.set_static_mesh(mesh)
 for slot,mat in enumerate(mats):w.static_mesh_component.set_material(slot,mat)
 m=unreal.load_asset(folder+'/SM_'+name);assert m
 a=actors.spawn_actor_from_class(unreal.StaticMeshActor,pos,unreal.Rotator());a.set_actor_label('Baked '+name+' plant');a.tags=['BakedPlant'];a.static_mesh_component.set_static_mesh(m);a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
for a in actors.get_all_level_actors():
 if 'QualityWide' in [str(t) for t in a.tags]:
  p=unreal.Vector(850,-1900,630);a.set_actor_location(p,False,True);a.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(p,unreal.Vector(0,0,190)),False);a.get_cine_camera_component().set_editor_property('current_focal_length',35.0)
assert sub.save_current_level()
# Editor-only workflow tool uses existing source fields and never overwrites an asset.
workflow='/LivingVines/Examples/LV_BakeWorkflow'
assert not lib.does_asset_exist(workflow)
assert sub.new_level_from_template(workflow,'/LivingVines/Examples/LV_BotanicalStudy')
source=next(a for a in actors.get_all_level_actors() if isinstance(a,unreal.LivingVineField) and 'AreaA' in [str(t) for t in a.tags])
tool=actors.spawn_actor_from_class(unreal.LivingVinesBakeTool,unreal.Vector(),unreal.Rotator());tool.set_actor_label('Bake Tool - choose a new asset path');tool.set_editor_property('source_field',source)
assert sub.save_current_level()
unreal.log('LIVING_BAKE_ASSETS_PASS folder='+folder)
