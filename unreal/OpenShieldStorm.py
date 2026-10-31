"""Discover and open the new review asset; never change a map or play state."""
import unreal
unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(['/Game/Combat/Animations/Prototypes'],True)
asset=unreal.load_asset('/Game/Combat/Animations/Prototypes/A_ShieldStorm_RunInsert_Draft')
assert asset
unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([asset])
unreal.log('[ShieldStorm] Run-insert review draft opened; no skill bindings changed.')
