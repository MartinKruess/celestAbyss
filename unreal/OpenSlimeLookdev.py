"""Open only the saved idle comparison board; keep production gameplay untouched."""
import unreal as u

editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world(), 'End gameplay before opening the comparison map'
assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(), 'Save the current map first'
registry = u.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(['/Game/Creatures/Slimes/Lookdev'], True)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
assert levels.load_level('/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev')
eye = u.Vector(0, -530, 310)
editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, u.Vector(0, 30, 45)))
levels.editor_set_game_view(True)
u.get_editor_subsystem(u.EditorActorSubsystem).clear_actor_selection_set()
u.log('SLIME_LOOKDEV_OPEN: 4 idle forms and 5 poison feeding checkpoints; visual drafts only.')
