"""Open the saved Executioner's Wrath swing study at blade contact."""
import unreal as u

folder = "/Game/Combat/Animations/CrystalGreataxe/ZornDesHenkers_TiefesAusholen"
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(f"{folder}/L_ZornDesHenkers_TiefesAusholen")
sequence = u.load_asset(f"{folder}/LS_ZornDesHenkers_TiefesAusholen")
assert sequence and u.LevelSequenceEditorBlueprintLibrary.open_level_sequence(sequence)
eye, focus = u.Vector(310, 137, 132), u.Vector(0, 52, 87)
u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
    eye, u.MathLibrary.find_look_at_rotation(eye, focus))
u.LevelSequenceEditorBlueprintLibrary.set_current_time(31)
u.LevelSequenceEditorBlueprintLibrary.force_update()
u.log("EXECUTIONER_SWING_REVIEW_OPEN")

