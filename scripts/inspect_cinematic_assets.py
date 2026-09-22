import unreal, json
paths = ["/Game/Megascans/3D_Plants/Silvery_Glade_Fern_xf5lebcqx/S_Silvery_Glade_Fern_xf5lebcqx_Var1_lod0","/Game/Megascans/3D_Plants/Silvery_Glade_Fern_xf5lebcqx/S_Silvery_Glade_Fern_xf5lebcqx_Var2_lod0","/Game/Megascans/3D_Assets/Old_Wooden_Log_wcolfdz/S_Old_Wooden_Log_wcolfdz_lod0_Var1","/Game/Megascans/3D_Assets/Nordic_Forest_Ledge_Rock_Medium_xeumdd1/S_Nordic_Forest_Ledge_Rock_Medium_xeumdd1_lod0_Var1","/Game/Environments/SceneRP/04Environment/NordicConiferBiome/Meshes/Scatter/Moss_Clump_01/SM_Moss_Clump_01","/Game/Environments/SceneRP/02Vegetation/Meadow_Environment_Set/Environment/Foliage/Meshes/SM_mushroom_01","/Game/Megascans/3D_Plants/Blackberry_vkmofctha/S_Blackberry_vkmofctha_Var1_lod1","/Game/Megascans/3D_Plants/Blackberry_vkmofctha/S_Blackberry_vkmofctha_Var2_lod1"]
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
with open(unreal.Paths.project_dir()+'Saved/JFA/cinematic-assets.json','w') as f: json.dump(report,f,indent=2)
unreal.log('CINEMA_ASSETS_PASS '+json.dumps(report))
# ExecutePythonScript owns engine shutdown.
