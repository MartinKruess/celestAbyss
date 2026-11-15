"""Open the saved Rogue stance review without regenerating the user's pose."""
import unreal as u

root = "/Game/Combat/Previews/"
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
if editor.get_editor_world().get_name() != "L_RogueFourStances":
    assert levels.load_level(root + "L_RogueFourStances")

sequence = u.load_asset(root + "Rogue/LS_Rogue_Dolche_Kampfbereit")
sequencer = u.LevelSequenceEditorBlueprintLibrary
assert sequence and sequencer.open_level_sequence(sequence)
sequencer.set_current_time(0)
sequencer.force_update()
eye, target = u.Vector(0, 530, 165), u.Vector(0, 0, 93)
editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, target))
