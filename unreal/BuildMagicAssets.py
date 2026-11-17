import unreal
if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
    raise RuntimeError('Stop PIE before authoring animation assets.')
if not unreal.CelestMagicEditorLibrary.build_magic_assets():
    raise RuntimeError('Magic asset authoring failed.')
unreal.log('[CelestMagicAssets] Ready.')
