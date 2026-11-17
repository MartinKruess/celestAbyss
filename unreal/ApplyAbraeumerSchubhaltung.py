"""Carry the user-authored AbrÃ¤umer pose through both forward steps."""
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
anchor = rig.components(hold)
# Reconstruct the low, forward two-hand guard from the earlier editor view.
for side, delta in (("r", (4., 4., -16.)), ("l", (5., 5., -10.))):
    shoulder = anchor["upperarm_"+side]["p"]
    elbow = anchor["lowerarm_"+side]["p"]
    hand = anchor["hand_"+side]
    target = rig.add(hand["p"], delta)
    pole = rig.add(rig.sub(elbow, shoulder), (0., -8., -5.))
    solve_arm(hold, side, target, hand["q"], pole)
    wrist = "hand_" + side
    hold[wrist]["q"] = rig.slerp(hold[wrist]["q"], base[wrist]["q"], .65)

frames, axe_keys = [], []
dock_q = u.Rotator(*dock["rotation"]).quaternion().to_tuple()
for frame in range(end + 1):
    pose = sample(frame)
    if 7 <= frame < 46:
        weight = 1. if frame <= 40 else 1. - smooth((frame - 40.) / 6.)
        for bone in upper:
            pose[bone]["p"] = mix(pose[bone]["p"], hold[bone]["p"], weight)
            pose[bone]["q"] = rig.slerp(pose[bone]["q"], hold[bone]["q"], weight)
    bones = rig.components(pose)
    if 7 <= frame < 46:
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

scaffold = scaffold[:scaffold.index("tools =")]
scaffold = scaffold.replace('clip = duplicate_or_load(original.get_path_name(), folder + f"A_{name}_Draft")', 'clip = original')
assert 'clip = original' in scaffold
protected = copy.deepcopy(frames[:7])
exec(scaffold)
for frame, expected in enumerate(protected):
    actual = sample(frame)
    for bone in rig.names:
        assert rig.length(rig.sub(actual[bone]["p"], expected[bone]["p"])) < .05, (frame,bone)
        assert abs(rig.dot(actual[bone]["q"], expected[bone]["q"])) > .99999, (frame,bone)
assert assets.save_loaded_asset(original, False)
print("ABRAEUMER_RECONSTRUCTED", original.get_path_name())
