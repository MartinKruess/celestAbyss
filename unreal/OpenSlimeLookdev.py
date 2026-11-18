"""Open only the saved idle comparison board; keep production gameplay untouched."""
import unreal as u

editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world(), 'End gameplay before opening the comparison map'
assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(), 'Save the current map first'
registry = u.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(['/Game/Creatures/Slimes/Lookdev'], True)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
assert levels.load_level('/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev')
has_metal = any(a.get_actor_label() == 'Metal Review Kampfform'
                for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors())
eye = u.Vector(-85, -600, 330) if has_metal else u.Vector(0, -530, 310)
aim = u.Vector(-85, 80, 45) if has_metal else u.Vector(0, 30, 45)
editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, aim))
levels.editor_set_game_view(True)
u.get_editor_subsystem(u.EditorActorSubsystem).clear_actor_selection_set()
u.log('SLIME_LOOKDEV_OPEN: original, poison, metal and berry; 5 poison checkpoints; '
      + ('metal neutral/combat comparison present.' if has_metal else 'metal colour reference only.'))
