import unreal
mel=unreal.MaterialEditingLibrary
for folder in ['Art','Cinematic']:
    for name in ['M_LivingVine','M_LivingLeaf']:
        m=unreal.load_asset('/Game/'+folder+'/'+name)
        assert m
        matched=0
        for e in mel.get_material_expressions(m):
            if isinstance(e,unreal.MaterialExpressionCustom) and 'Texture2DSampleLevel(PlantState,' in e.get_editor_property('code'):
                u='(Index+0.5)/8192.0' if name=='M_LivingLeaf' else 'Index'
                e.set_editor_property('code','float u='+u+'; return Texture2DSampleLevel(PlantState,PlantStateSampler,float2(frac(u),(floor(u)+0.5)/8.0),0).r;')
                matched+=1
        assert matched==1
        mel.recompile_material(m)
        assert unreal.EditorAssetLibrary.save_loaded_asset(m)
unreal.log('PLANT_CAPACITY_MATERIALS_PASS')
unreal.EditorPythonScripting.set_keep_python_script_alive(False)
