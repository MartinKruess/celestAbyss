import unreal
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert not editor.get_game_world(),'Stop PIE before opening knight review'
unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(['/Game/Combat/Animations/Knight','/Game/Combat/Previews'],True)
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Combat/Previews/L_KnightStatesGripReview')
eye=unreal.Vector(770,-315,330);center=unreal.Vector(0,-315,95)
editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,center))
unreal.log('Knight four-state draft review opened; runtime remains unchanged.')
