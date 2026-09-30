import unreal
lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
mp='/LivingVines/Examples/LV_TimelineStudy';assert not lib.does_asset_exist(mp)
assert sub.new_level_from_template(mp,'/LivingVines/Examples/LV_BotanicalStudy')
fields=[a for a in actors.get_all_level_actors() if isinstance(a,unreal.LivingVineField)]
a=next(x for x in fields if 'AreaA' in [str(t) for t in x.tags]);b=next(x for x in fields if 'AreaB' in [str(t) for t in x.tags]);b.set_editor_property('initial_plant_locations',[])
take=unreal.load_asset('/LivingVines/Art/Timelines/DA_GardenTake');assert take
assert a.set_timeline(take);a.set_sequence_time(0)
seqpath='/LivingVines/Examples/Sequences/LS_GardenTake';assert not lib.does_asset_exist(seqpath)
seq=assets.create_asset('LS_GardenTake','/LivingVines/Examples/Sequences',unreal.LevelSequence,unreal.LevelSequenceFactoryNew());assert seq
seq.set_display_rate(unreal.FrameRate(60,1));seq.set_tick_resolution_directly(unreal.FrameRate(60,1));seq.set_playback_start(0);seq.set_playback_end(1081)
binding=seq.add_possessable(a);track=binding.add_track(unreal.MovieSceneFloatTrack);track.set_property_name_and_path('SequenceTime','SequenceTime');section=track.add_section();section.set_range(0,1081)
channel=section.get_all_channels()[0]
for frame,value in [(0,0.0),(1080,18.0)]:channel.add_key(unreal.FrameNumber(frame),value,interpolation=unreal.MovieSceneKeyInterpolation.LINEAR)
assert lib.save_loaded_asset(seq)
player=actors.spawn_actor_from_class(unreal.LevelSequenceActor,unreal.Vector(),unreal.Rotator());player.set_actor_label('Garden Take - open in Sequencer');player.set_sequence(seq)
settings=player.get_editor_property('playback_settings');settings.set_editor_property('auto_play',False);settings.set_editor_property('pause_at_end',True);player.set_editor_property('playback_settings',settings)
for x in actors.get_all_level_actors():
 if isinstance(x,unreal.LivingVinesExampleInput):actors.destroy_actor(x)
tool=actors.spawn_actor_from_class(unreal.LivingVinesTimelineTool,unreal.Vector(),unreal.Rotator());tool.set_actor_label('Timeline Tool - record a new take');tool.set_editor_property('source_field',a)
bake=actors.spawn_actor_from_class(unreal.LivingVinesBakeTool,unreal.Vector(),unreal.Rotator());bake.set_actor_label('Bake current Sequencer pose');bake.set_editor_property('source_field',a)
assert sub.save_current_level()
unreal.log('LIVING_TIMELINE_ASSETS_PASS')
