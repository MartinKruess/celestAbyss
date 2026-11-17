"""Carry the user-authored Abräumer pose through both forward steps."""
from pathlib import Path
import re

builder = Path(__file__).with_name("BuildGreataxeSchmetterschlag.py")
source = builder.read_text(encoding="utf-8")
exec(source[:source.index("# Frame, axe origin")])

skill, name = 3, "Abraeumer_Schubhaltung"
label_prefix = "3 "
folder = f"/Game/Combat/Animations/CrystalGreataxe/{name}/"
original = u.load_asset("/Game/Combat/Animations/CrystalGreataxe/Abraeumer_V2/A_Abraeumer_V2_Draft")
assert original
opts.set_editor_property("extract_root_motion", False)
end = round(original.get_play_length() * 60)
assert end >= 46

upper = {bone for bone in rig.names if re.match(r"^(clavicle|upperarm|lowerarm|hand|thumb|index|middle|ring|pinky|weapon)", bone)}

def sample(frame):
    evaluation = u.AnimPoseExtensions.get_anim_pose_at_time(original, frame / 60., opts)
    return {bone: rig.packed(u.AnimPoseExtensions.get_bone_pose(evaluation, bone, u.AnimPoseSpaces.LOCAL))
            for bone in rig.names}

hold = sample(7)
frames, axe_keys = [], []
dock_q = u.Rotator(*dock["rotation"]).quaternion().to_tuple()
for frame in range(end + 1):
    pose = sample(frame)
    if 8 <= frame < 46:
        weight = 1. if frame <= 40 else 1. - smooth((frame - 40.) / 6.)
        for bone in upper:
            pose[bone]["p"] = mix(pose[bone]["p"], hold[bone]["p"], weight)
            pose[bone]["q"] = rig.slerp(pose[bone]["q"], hold[bone]["q"], weight)
    bones = rig.components(pose)
    if 8 <= frame < 46:
        for marker, target in (("ik_hand_r", "hand_r"), ("ik_hand_l", "hand_l"), ("ik_hand_gun", "hand_r")):
            parent = bones[rig.parents[marker]]
            pose[marker]["p"] = rig.rotate(rig.inv(parent["q"]), rig.sub(bones[target]["p"], parent["p"]))
            pose[marker]["q"] = rig.qmul(rig.inv(parent["q"]), bones[target]["q"])
    grip = bones["hand_r"]
    axe_keys.append((rig.add(grip["p"], rig.rotate(grip["q"], dock["position"])), rig.qmul(grip["q"], dock_q)))
    frames.append(pose)

scaffold = source[source.index("def duplicate_or_load"):source.index("hit_p, hit_q = axe_keys[impact]")]
scaffold = scaffold.replace("stance.get_path_name()", "original.get_path_name()")
# Evaluated poses include additive editor layers. Remove their source curves
# on the duplicate before baking, so the manual correction is applied once.
scaffold = scaffold.replace("    controller.set_frame_rate", """    for curve in u.AnimationLibrary.get_animation_curve_names(clip, u.RawCurveTrackTypes.RCT_TRANSFORM):
        u.AnimationLibrary.remove_curve(clip, curve, False)
    controller.set_frame_rate""")
exec(scaffold)
assert assets.save_loaded_asset(clip, False)
assert assets.save_loaded_asset(sequence, False)
eye, focus = V(290, 220, 155), V(0, 50, 100)
editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, focus))
assert levels.save_current_level()
print("ABRAEUMER_HOLD_SAVED", clip.get_path_name())
