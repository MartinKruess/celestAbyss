"""Create the small local menu level. Never overwrite an existing authored level."""
import unreal
path = '/Game/Frontend/L_Frontend'
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist(path):
    if not levels.load_level(path):
        raise RuntimeError('Existing frontend level could not be loaded')
else:
    if not levels.new_level(path):
        raise RuntimeError('Frontend level could not be created')
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
settings = world.get_world_settings()
settings.set_editor_property('default_game_mode', unreal.CelestFrontendGameMode)
if not levels.save_current_level():
    raise RuntimeError('Frontend level could not be saved')
unreal.log('[CelestFrontend] Menu level saved; no gameplay pawn or scenery added.')
