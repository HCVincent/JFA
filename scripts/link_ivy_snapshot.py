import unreal,json,os
base='/LivingVines/Examples/CinematicStudy'
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
state=json.load(open(os.path.join(unreal.Paths.project_dir(),'.harness/ivy-foliage-state.json'),encoding='utf-8'))
asset=state['bake']['snapshot']['asset'];mesh=unreal.load_asset(asset);assert mesh
assert levels.load_level(base+'/LV_IvyFoliage')
source=next(a for a in actors.get_all_level_actors() if isinstance(a,unreal.LivingVineField) and 'CornerDense' in [str(t) for t in a.tags])
view=next((a for a in actors.get_all_level_actors() if 'IvySnapshot' in [str(t) for t in a.tags]),None)
view=view or actors.spawn_actor_from_class(unreal.StaticMeshActor,source.get_actor_location())
part=view.get_component_by_class(unreal.StaticMeshComponent)
part.set_mobility(unreal.ComponentMobility.MOVABLE);part.set_static_mesh(mesh)
view.set_actor_transform(source.get_actor_transform(),False,False)
part.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
view.tags=['IvySnapshot'];view.set_actor_label('IvySnapshot_ActualGPU_Mature')
part.set_visibility(False)
view.set_actor_hidden_in_game(True)
assert levels.save_current_level()
unreal.log('IVY_SNAPSHOT_LINK_PASS '+asset)
