"""Open the completed refined arrow, also while a gameplay session is running."""
import unreal
path='/Game/Combat/Projectiles/Arrow/Refined/SM_Arrow_Refined'
unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(['/Game/Combat/Projectiles/Arrow/Refined'],True)
mesh=unreal.load_asset(path)
if not isinstance(mesh,unreal.StaticMesh):raise RuntimeError('Refined arrow is missing')
unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([mesh])
unreal.log('[CelestArrow] Refined arrow opened')
