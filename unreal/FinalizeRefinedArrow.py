"""Run with -ExecutePythonScript in the isolated full editor, outside PIE."""
import unreal
mesh=unreal.load_asset('/Game/Combat/Projectiles/Arrow/Refined/SM_Arrow_Refined')
options=unreal.StaticMeshReductionOptions()
options.auto_compute_lod_screen_size=False
options.reduction_settings=[unreal.StaticMeshReductionSettings(percent_triangles=r,screen_size=s) for r,s in [(1.,1.),(.25,.20),(.08,.06)]]
sub=unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
if sub is None or sub.set_lods(mesh,options)!=3:raise RuntimeError('Could not create three arrow detail levels')
if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):raise RuntimeError('Could not save arrow detail levels')
unreal.log('[CelestArrow] Three arrow detail levels saved')
