"""Separate saved fixtures. Original reference maps/cameras/assets are unchanged."""
import unreal,time,os
exec(compile(open(os.path.join(os.path.dirname(__file__),'create_contact_materials.py'),encoding='utf-8').read(),'create_contact_materials.py','exec'))
lib=unreal.EditorAssetLibrary;levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
base='/Game/Diagnostics/CrazyIvy'
neutral='-ContactNeutral' in unreal.SystemLibrary.get_command_line()
dest=base+('/LV_ContactNeutral' if neutral else '/LV_ContactIvy')
src=base+('/LV_ExploringNeutral' if neutral else '/LV_ExploringIvy')
assert levels.load_level(dest) if lib.does_asset_exist(dest) else levels.new_level_from_template(dest,src)
art_path=base+'/DA_ContactCanopy';art=unreal.load_asset(art_path) or lib.duplicate_asset(base+'/DA_ExploringIvy',art_path)
for k,v in dict(contact_canopy=True,exploring_growth=True,organized_foliage=True,internode_length=3.,main_length=850.,side_length=235.,twig_length=100.,stem_radius=.85,branch_density=1.25,leaf_spacing=3.6,leaf_density=1.45,leaf_scale=1.,leaf_separation=0.,tip_leaf_falloff=.4,direction_weight=.055,meander=.4,max_unsupported_length=110.,shoot_gravity=.85,description='Contact-aware attached axes, short bearing shoots and gravity-constrained explorers. Art review required.').items():art.set_editor_property(k,v)
assert lib.save_loaded_asset(art)
fields=[a for a in actors.get_all_level_actors() if isinstance(a,unreal.LivingVineField)];assert len(fields)==3
for f in fields:
 f.set_editor_property('art_preset',art)
 f.set_editor_property('leaf_material',unreal.load_asset('/LivingVines/Materials/M_LV_ContactLeaf'))
 f.preview_garden()
unreal.EditorPythonScripting.set_keep_python_script_alive(True);handle=None;deadline=time.monotonic()+180
def finish(delta):
 if all(not f.is_garden_generating() for f in fields):
  unreal.unregister_slate_post_tick_callback(handle)
  try:assert levels.save_current_level();unreal.log('CONTACT_CANOPY_ASSETS_PASS')
  finally:unreal.EditorPythonScripting.set_keep_python_script_alive(False)
 elif time.monotonic()>deadline:
  unreal.unregister_slate_post_tick_callback(handle);unreal.log_error('CONTACT_CANOPY_ASSETS_TIMEOUT');unreal.EditorPythonScripting.set_keep_python_script_alive(False)
handle=unreal.register_slate_post_tick_callback(finish)
