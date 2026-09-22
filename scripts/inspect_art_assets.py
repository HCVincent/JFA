import unreal, json
paths = ["/Game/Environments/SceneRP/04Environment/PostSovietWorld/Meshes/SM_VineLeaf01","/Game/Environments/SceneRP/04Environment/PostSovietWorld/Meshes/SM_VineLeaf02","/Game/Megascans/3D_Assets/Mossy_Forest_Rock_vimrfjsaw/S_Mossy_Forest_Rock_vimrfjsaw_lod0_Var1","/Game/Megascans/Surfaces/Juniper_Branch_Bark_vgkibcamw/T_Juniper_Branch_Bark_vgkibcamw_4K_D","/Game/Megascans/Surfaces/Juniper_Branch_Bark_vgkibcamw/T_Juniper_Branch_Bark_vgkibcamw_4K_N","/Game/Megascans/Surfaces/Rocky_Forest_Floor_vl0gaiso/T_Rocky_Forest_Floor_vl0gaiso_2K_D","/Game/Megascans/Surfaces/Rocky_Forest_Floor_vl0gaiso/T_Rocky_Forest_Floor_vl0gaiso_2K_N"]
report=[]
for p in paths:
    a=unreal.load_asset(p)
    assert a, p
    item={'path':p,'class':a.get_class().get_name()}
    if isinstance(a,unreal.StaticMesh):
        b=a.get_bounds()
        item['bounds']={'origin':str(b.origin),'extent':str(b.box_extent)}
        item['materials']=[str(s.material_interface.get_path_name()) if s.material_interface else None for s in a.get_editor_property('static_materials')]
        assert all(item['materials']), p
    report.append(item)
with open(unreal.Paths.project_dir()+'Saved/JFA/art-assets.json','w') as f: json.dump(report,f,indent=2)
unreal.log('ART_ASSETS_PASS '+json.dumps(report))
# ExecutePythonScript owns engine shutdown.
