"""Relax the wrists in Rogue stance 3 using a separate animation asset."""
import ast
import math
from pathlib import Path
import unreal as u

base = "/Game/Combat/Previews/"
assets = u.EditorAssetLibrary
seq = u.LevelSequenceEditorBlueprintLibrary.get_current_level_sequence()
assert seq and seq.get_name() == "LS_Rogue_Dolche_Kampfbereit"
assert assets.save_loaded_asset(seq, True)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert editor.get_editor_world().get_name() == "L_RogueFourStances"
actor = next(a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
             if a.get_actor_label() == "Schurken-Vorschau | 3  Annaeherung")
body = actor.skeletal_mesh_component
source = u.load_asset(base + "Gladiator/A_Gladiator_Prepare_Draft")
path = base + "Rogue/A_Rogue_Annaeherung"
clip = u.load_asset(path) if assets.does_asset_exist(path) else assets.duplicate_asset(source.get_path_name(), path)
assert clip
tree = ast.parse(Path(__file__).with_name("GestureRig.py").read_text(encoding="utf-8"))
ns = {"math": math}
exec(compile(ast.Module(body=[n for n in tree.body if isinstance(n, ast.FunctionDef)], type_ignores=[]),
             "GestureRig.py", "exec"), ns)
model = source.get_editor_property("data_model_interface")
frames = model.get_number_of_keys() if hasattr(model, "get_number_of_keys") else 2
assert frames == 2, frames
options = u.AnimPoseEvaluationOptions()
pose = u.AnimPoseExtensions.get_anim_pose_at_time(source, 0., options)
world, local = u.AnimPoseSpaces.WORLD, u.AnimPoseSpaces.LOCAL
def bone(name, space=world):
    return u.AnimPoseExtensions.get_bone_pose(pose, name, space)
def pos(name):
    return tuple(bone(name).translation.to_tuple())

controller = clip.get_editor_property("controller")
controller.open_bracket("Schurke: Handgelenke in der Annäherung", False)
try:
    for side in ("l", "r"):
        hand, forearm = "hand_" + side, "lowerarm_" + side
        axis = ns["sub"](pos(hand), pos(forearm))
        palm = ns["sub"](pos("middle_01_" + side), pos(hand))
        delta = ns["between"](palm, axis)
        angle = 2 * math.acos(min(1., abs(delta[3])))
        fraction = min(.40, math.radians(10) / max(angle, 1e-8))
        delta = ns["slerp"]((0., 0., 0., 1.), delta, fraction)
        parent = tuple(bone(forearm).rotation.to_tuple())
        change = ns["qmul"](ns["qmul"](ns["inv"](parent), delta), parent)
        original = bone(hand, local)
        rotation = u.Quat(*ns["qmul"](change, tuple(original.rotation.to_tuple())))
        assert controller.set_bone_track_keys(hand, [original.translation]*frames,
                                              [rotation]*frames, [original.scale3d]*frames, False)
        u.log(f"ROGUE_WRIST {side} {math.degrees(angle*fraction):.1f} degrees")
finally:
    controller.close_bracket(False)
assert assets.save_loaded_asset(clip, False)
body.override_animation_data(clip, False, False, 0., 1.)
assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level()
u.log("ROGUE_WRISTS_SAVED")
