import unreal,json,os
root=unreal.Paths.project_dir();state=json.load(open(os.path.join(root,'.harness/ivy-foliage-state.json'),encoding='utf-8'))
src=state['bake']['snapshot']['asset'];dst=src.replace('/Art/Baked/Ivy/','/Art/IvySnapshots/')
assert src!=dst and unreal.EditorAssetLibrary.does_asset_exist(src)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);assert levels.load_level('/LivingVines/Examples/CinematicStudy/LV_IvyFoliage')
assert unreal.EditorAssetLibrary.rename_asset(src,dst)
mesh=unreal.load_asset(dst);assert mesh
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
snapshot=next(a for a in actors.get_all_level_actors() if 'IvySnapshot' in [str(t) for t in a.tags])
snapshot.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(mesh)
assert unreal.EditorAssetLibrary.save_loaded_asset(mesh);assert levels.save_current_level()
with open(os.path.join(root,'Saved/IvyFoliage/renamed-snapshot.json'),'w') as f:json.dump(dict(source=src,destination=dst),f)
unreal.log('IVY_SNAPSHOT_RELOCATE_PASS '+dst)
