"""Open a baked Wizard animation on Quinn, without starting a game."""
import unreal
registry=unreal.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(['/Game/Combat/Animations/Wizard'],True)
asset=unreal.load_asset('/Game/Combat/Animations/Wizard/A_Herby_Attack01Anim')
unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([asset])
unreal.log('[CelestWizard] Opened baked hand-cast preview on Quinn.')
