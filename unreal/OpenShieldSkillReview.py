"""Open retargeted animation review assets without changing gameplay or map."""
import unreal
unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(['/Game/Combat/Animations/Shield'],True)
assets=[unreal.load_asset('/Game/Combat/Animations/Shield/'+n) for n in ['A_Knight_094_Schildstoss_Quinn','A_ShieldStorm_Quinn']]
assert all(assets)
unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets(assets)
unreal.log('[ShieldSkills] Retargeted strike and charge opened for visual review.')
