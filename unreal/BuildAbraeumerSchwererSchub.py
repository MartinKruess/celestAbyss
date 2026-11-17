"""Refine the saved Abräumer preview without overwriting its source."""
from pathlib import Path

source = Path(__file__).with_name("BuildGreataxeSchmetterschlag.py").read_text(encoding="utf-8")
exec(source[:source.index("# Frame, axe origin")])

name = "Abraeumer_Abdruck"
folder = f"/Game/Combat/Animations/CrystalGreataxe/{name}/"
label_prefix = "3 "
original = u.load_asset(
    "/Game/Combat/Animations/CrystalGreataxe/Abraeumer_Schubhaltung/A_Abraeumer_Schubhaltung_Draft"
)
assert original
opts.set_editor_property("extract_root_motion", False)
end = round(original.get_play_length() * 60)
assert end >= 65
dock_q = u.Rotator(*dock["rotation"]).quaternion().to_tuple()

def ramp(frame, start, finish):
    return smooth(min(1., max(0., (frame - start) / (finish - start))))

def read_pose(frame):
    sample = u.AnimPoseExtensions.get_anim_pose_at_time(original, frame / 60., opts)
    return {bone: rig.packed(u.AnimPoseExtensions.get_bone_pose(sample, bone, u.AnimPoseSpaces.LOCAL))
            for bone in rig.names}

def weapon_pose(bones):
    hand = bones["hand_r"]
    return rig.add(hand["p"], rig.rotate(hand["q"], dock["position"])), rig.qmul(hand["q"], dock_q)

guard = rig.components(read_pose(16))
guard_p, guard_q = weapon_pose(guard)
grip_offsets = {side: rig.rotate(rig.inv(guard_q), rig.sub(guard["hand_" + side]["p"], guard_p))
                for side in "rl"}
grip_wrists = {side: rig.qmul(rig.inv(guard_q), guard["hand_" + side]["q"]) for side in "rl"}
strike = rig.components(read_pose(53))
strike_p, strike_q = weapon_pose(strike)
frames, axe_keys, errors = [], [], []

for frame in range(end + 1):
    # Compress the two advances, then spend the recovered frames on the draw.
    source_frame = frame
    if 10 < frame <= 34:
        source_frame = 10 + (frame - 10) * 30 / 24
    elif 34 < frame < 53:
        source_frame = 40 + (frame - 34) * 13 / 19
    pose = read_pose(source_frame)
    original_bones = rig.components(pose)
    original_p, original_q = weapon_pose(original_bones)
    weight = ramp(frame, 7, 13) * (1. - ramp(frame, 59, 69))
    push = ramp(frame, 8, 13) * (1. - ramp(frame, 33, 42))
    drive = max(ramp(frame, 11, 16) * (1. - ramp(frame, 16, 22)),
                ramp(frame, 22, 27) * (1. - ramp(frame, 27, 33)))
    brace = 12. * push + 3. * drive
    draw = ramp(frame, 36, 43) * (1. - ramp(frame, 43, 53))
    if push:
        parent = original_bones[rig.parents["pelvis"]]
        pelvis_shift = (0., 6. * drive, -8. * push + 2. * drive)
        pose["pelvis"]["p"] = rig.add(pose["pelvis"]["p"], rig.rotate(rig.inv(parent["q"]), pelvis_shift))
        for side in "rl":
            thigh, knee, foot = (original_bones[bone + "_" + side] for bone in ("thigh", "calf", "foot"))
            rig.solve_leg(pose, side, foot["p"], rig.sub(knee["p"], thigh["p"]))
            foot_parent = rig.components(pose)[rig.parents["foot_" + side]]
            pose["foot_" + side]["q"] = rig.qmul(rig.inv(foot_parent["q"]), foot["q"])
    for bone, share in (("spine_01", .3), ("spine_03", .45), ("spine_05", .25)):
        tilt = rig.axisq((1, 0, 0), math.radians((-brace + 5. * draw) * share))
        turn = rig.axisq((0, 0, 1), math.radians(-17. * draw * share))
        rig.turn(pose, bone, rig.qmul(turn, tilt))

    # Lead with the shaft during the push. Pull back from the torso for
    # the windup, then interpolate directly to the existing strike contact.
    position = rig.add(original_p, (0., 5. * push + 5. * drive, 0.))
    rotation = original_q
    if 36 <= frame <= 53:
        travel = ramp(frame, 43, 53)
        pelvis = original_bones["pelvis"]["p"]
        guard_relative = rig.sub(guard_p, guard["pelvis"]["p"])
        windup_p = rig.add(rig.add(pelvis, guard_relative), (-5., -15., 5.))
        windup_q = rig.qmul(rig.axisq((1, 0, 0), math.radians(24.)), guard_q)
        blend = ramp(frame, 36, 43)
        position = mix(position, mix(windup_p, strike_p, travel), blend)
        rotation = rig.slerp(rotation, rig.slerp(windup_q, strike_q, travel), blend)

    if weight:
        body = rig.components(pose)
        offsets = {}
        for side in "rl":
            old_offset = rig.rotate(rig.inv(original_q), rig.sub(original_bones["hand_" + side]["p"], original_p))
            offsets[side] = mix(old_offset, grip_offsets[side], weight)
        # Move the common grip back within reach before solving either arm.
        for _ in range(12):
            for side in "rl":
                shoulder, elbow, hand = (body[bone + "_" + side]["p"] for bone in ("upperarm", "lowerarm", "hand"))
                reach = rig.length(rig.sub(elbow, shoulder)) + rig.length(rig.sub(hand, elbow)) - 1.
                delta = rig.sub(rig.add(position, rig.rotate(rotation, offsets[side])), shoulder)
                distance = rig.length(delta)
                if distance > reach:
                    position = rig.add(position, rig.mul(delta, reach / distance - 1.))
        for side in "rl":
            upper, lower, wrist = (bone + "_" + side for bone in ("upperarm", "lowerarm", "hand"))
            target = rig.add(position, rig.rotate(rotation, offsets[side]))
            hand_rotation = rig.slerp(original_bones[wrist]["q"], rig.qmul(rotation, grip_wrists[side]), weight)
            pole = mix(rig.sub(body[lower]["p"], body[upper]["p"]),
                       rig.sub(guard[lower]["p"], guard[upper]["p"]), weight)
            errors.append(solve_arm(pose, side, target, hand_rotation, pole))
            pose[wrist]["q"] = rig.slerp(pose[wrist]["q"], base[wrist]["q"], .72 * weight)
        solved = rig.components(pose)
        for marker, target in (("ik_hand_r", "hand_r"), ("ik_hand_l", "hand_l"), ("ik_hand_gun", "hand_r"),
                               ("ik_foot_r", "foot_r"), ("ik_foot_l", "foot_l")):
            parent = solved[rig.parents[marker]]
            pose[marker]["p"] = rig.rotate(rig.inv(parent["q"]), rig.sub(solved[target]["p"], parent["p"]))
            pose[marker]["q"] = rig.qmul(rig.inv(parent["q"]), solved[target]["q"])
    frames.append(pose)
    axe_keys.append((position, rotation))

assert max(errors) < .5, max(errors)
scaffold = source[source.index("def duplicate_or_load"):source.index("hit_p, hit_q = axe_keys[impact]")]
exec(scaffold)
assert assets.save_loaded_asset(clip, False)
assert assets.save_loaded_asset(sequence, False)
eye, focus = V(290, 220, 155), V(0, 50, 100)
editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, focus))
assert levels.save_current_level()
assert sequencer.open_level_sequence(sequence)
sequencer.set_current_time(16)
sequencer.force_update()
print("ABRAEUMER_SCHWERER_SCHUB_SAVED", clip.get_path_name(), "max grip error cm", max(errors))
