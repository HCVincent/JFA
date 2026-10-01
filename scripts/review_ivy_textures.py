import unreal,os
out=os.path.join(unreal.Paths.project_saved_dir(),'IvyFoliage','TextureReview');os.makedirs(out,exist_ok=True)
for name in ['T_Ivy_CA','T_Ivy_N','T_Ivy_AORMH']:
    a=unreal.load_asset('/LivingVines/Art/Textures/'+name);assert a,name
    name=name.split('/')[-1]
    task=unreal.AssetExportTask();task.object=a;task.filename=os.path.join(out,name+'.png');task.automated=True;task.prompt=False;task.exporter=unreal.TextureExporterPNG();assert unreal.Exporter.run_asset_export_task(task),name
unreal.log('IVY_TEXTURE_REVIEW_PASS')
