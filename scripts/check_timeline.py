import unreal
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);assert sub.load_level('/LivingVines/Examples/LV_TimelineStudy')
a=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors();field=next(x for x in a if isinstance(x,unreal.LivingVineField) and 'AreaA' in [str(t) for t in x.tags])
take=field.get_editor_property('timeline');assert take and take.get_editor_property('duration_ticks')==1080 and len(take.get_editor_property('events'))==10
assert take.get_editor_property('preset') and len(take.get_editor_property('guides'))>0
assert field.seek_timeline(8),field.get_editor_property('timeline_error');assert field.get_simulation_time()==8.0
assert field.seek_timeline(1.5),field.get_editor_property('timeline_error');assert field.get_simulation_time()==1.5
seq=unreal.load_asset('/LivingVines/Examples/Sequences/LS_GardenTake');assert seq
bindings=seq.get_bindings();assert len(bindings)==1
tracks=bindings[0].get_tracks();assert len(tracks)==1 and tracks[0].get_property_name()=='SequenceTime'
assert len(tracks[0].get_sections()[0].get_all_channels()[0].get_keys())==2
reg=unreal.AssetRegistryHelpers.get_asset_registry();opts=unreal.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True)
todo=['/LivingVines/Examples/LV_TimelineStudy'];checked=set()
while todo:
 p=str(todo.pop())
 if p in checked:continue
 checked.add(p)
 for dep in reg.get_dependencies(unreal.Name(p),opts):
  d=str(dep);assert not d.startswith('/Game/'),(p,d)
  if d.startswith('/LivingVines/'):todo.append(d)
assert len(checked)>20
# Evaluate the saved native track in the real editor world, including GPU readback.
import math
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
def gpu():
 result=unreal.RenderingLibrary.read_render_target_raw(world,field.get_plant_state_texture(),False)
 values=result
 if isinstance(result,tuple):
  values=next(x for x in result if isinstance(x,(list,unreal.Array)))
 assert len(values)==65536
 data=[(v.r,v.g,v.b,v.a) for v in values]
 assert all(math.isfinite(c) for v in data for c in v)
 return data
expected={}
for t in [8.0,1.5]:
 assert field.seek_timeline(t)
 expected[t]=gpu()
created=unreal.LevelSequencePlayer.create_level_sequence_player(world,seq,unreal.MovieSceneSequencePlaybackSettings())
player,sequence_actor=created
assert player and sequence_actor
try:
 for t in [8.0,1.5]:
  params=unreal.MovieSceneSequencePlaybackParams(time=t,position_type=unreal.MovieScenePositionType.TIME,update_method=unreal.UpdatePositionMethod.JUMP)
  player.set_playback_position(params)
  assert field.get_simulation_time()==t
  actual=gpu();error=max(abs(a-b) for x,y in zip(actual,expected[t]) for a,b in zip(x,y))
  assert error==0,(t,error)
  unreal.log('LIVING_TIMELINE_EDITOR_SEQUENCE_GPU_PASS time='+str(t)+' max_error='+str(error)+' pixels='+str(len(actual)))
finally:
 player.stop()
 unreal.get_editor_subsystem(unreal.EditorActorSubsystem).destroy_actor(sequence_actor)
unreal.log('LIVING_TIMELINE_REOPEN_PASS dependencies='+str(len(checked)))
