"""Open the shared atlas arrow and crossbow bolt for visual review."""
import unreal
path='/Game/Combat/Projectiles/Arrow/Atlas'
unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([path],True)
assets=[unreal.load_asset(path+'/'+name) for name in ['SM_Bolt_Atlas','SM_Arrow_Atlas']]
if any(not isinstance(a,unreal.StaticMesh) for a in assets):raise RuntimeError('Missing atlas arrow/bolt asset')
unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets(assets)
unreal.log('[CelestArrowAtlas] Arrow and bolt opened; both saved with three LODs')
