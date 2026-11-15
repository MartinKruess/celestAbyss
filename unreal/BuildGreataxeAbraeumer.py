"""Build the complete two-step Abräumer animation in the review project."""
from pathlib import Path

builder = Path(__file__).with_name("BuildGreataxeSchmetterschlag.py")
source = builder.read_text(encoding="utf-8")

# Share the established rig, two-hand solver and Sequencer authoring routines.
exec(source[:source.index("# Frame, axe origin")])
skill, name = 3, "Abraeumer_V3"
label_prefix = "3 "
folder = "/Game/Combat/Animations/CrystalGreataxe/Abraeumer_V3/"
impact, end = 53, 84

def sweep_rotation(yaw, tilt):
    angle, pitch = math.radians(yaw), math.radians(tilt)
    shaft = V(-math.cos(angle)*math.cos(pitch), math.sin(angle)*math.cos(pitch), math.sin(pitch))
    edge = V(math.sin(angle), math.cos(angle), 0)
    return u.MathLibrary.make_rot_from_zx(shaft, edge).quaternion().to_tuple()

keys = [
    (0, rest_p, rest_q, 0.),
    (12, (0., 32., 111.), sweep_rotation(4, 8), -5.),
    (41, (0., 35., 112.), sweep_rotation(4, 8), -5.),
    (46, (-10., 29., 115.), sweep_rotation(22, 10), -18.),
    (53, (2., 41., 108.), sweep_rotation(88, 1), 4.),
    (62, (12., 30., 99.), sweep_rotation(150, -10), 20.),
    (84, rest_p, rest_q, 0.),
]

def progress(frame, start, finish):
    return min(1., max(0., (frame - start) / (finish - start)))

frames, axe_keys = [], []
max_grip_error = 0.
max_wrist_delta = 0.
for frame in range(end + 1):
    step_r = progress(frame, 12, 26)
    step_l = progress(frame, 26, 41)
    advance = 28. * (smooth(step_r) + smooth(step_l))
    stride = math.sin(math.pi*step_r) - math.sin(math.pi*step_l)
    load = math.sin(math.pi*progress(frame, 4, 65))
    pose = copy.deepcopy(base)
    parent = rest[rig.parents["pelvis"]]["q"]
    pose["pelvis"]["p"] = rig.add(pose["pelvis"]["p"], rig.rotate(rig.inv(parent), (3.*stride, advance, -4.*load - 1.5*abs(stride))))
    for side, step in (("r", step_r), ("l", step_l)):
        hip, knee, ankle = (rest[bone+"_"+side]["p"] for bone in ("thigh", "calf", "foot"))
        foot = rig.add(ankle, (0., 56.*smooth(step), 8.*math.sin(math.pi*step)))
        rig.solve_leg(pose, side, foot, rig.sub(knee, hip))
    for start, finish in zip(keys, keys[1:]):
        if frame <= finish[0]:
            weight = smooth(progress(frame, start[0], finish[0]))
            position = mix(start[1], finish[1], weight)
            rotation = rig.slerp(start[2], finish[2], weight)
            twist = start[3] + (finish[3] - start[3])*weight
            break
    twist += 7.*stride
    for bone, weight in (("spine_01", .35), ("spine_03", .4), ("spine_05", .25)):
        rig.turn(pose, bone, rig.qmul(rig.axisq((0, 0, 1), math.radians(twist*weight)),
                                     rig.axisq((1, 0, 0), math.radians(-8.*load*weight))))
    position = rig.add(position, (2.*stride, advance + 2.*abs(stride), -2.*abs(stride)))
    if frame == 0:
        pose = copy.deepcopy(base)
    else:
        body_pose = rig.components(pose)
        for _ in range(8):
            for side in "rl":
                shoulder, elbow, hand = (body_pose[bone+"_"+side]["p"] for bone in ("upperarm", "lowerarm", "hand"))
                reach = rig.length(rig.sub(elbow, shoulder)) + rig.length(rig.sub(hand, elbow)) - 1.
                delta = rig.sub(rig.add(position, rig.rotate(rotation, offsets[side])), shoulder)
                distance = rig.length(delta)
                if distance > reach:
                    position = rig.add(position, rig.mul(delta, reach / distance - 1.))
        for side in "rl":
            shoulder, elbow = (rest[bone+"_"+side]["p"] for bone in ("upperarm", "lowerarm"))
            target = rig.add(position, rig.rotate(rotation, offsets[side]))
            desired_wrist = rig.qmul(rotation, wrists[side])
            # Infer the forearm direction that would keep the fight-stance wrist.
            forearm = rig.sub(rest["hand_"+side]["p"], elbow)
            local_forearm = rig.rotate(rig.inv(rest["hand_"+side]["q"]), forearm)
            preferred_elbow = rig.sub(target, rig.rotate(desired_wrist, local_forearm))
            neutral_pole = rig.sub(elbow, shoulder)
            backward_pole = rig.add(neutral_pole, (0., -16., -5.))
            pole = mix(backward_pole, rig.sub(preferred_elbow, shoulder), .65)
            error = solve_arm(pose, side, target, desired_wrist, pole)
            wrist_bone = "hand_" + side
            neutral = base[wrist_bone]["q"]
            wanted = pose[wrist_bone]["q"]
            delta = math.degrees(2.*math.acos(min(1., abs(rig.dot(neutral, wanted)))))
            pose[wrist_bone]["q"] = rig.slerp(neutral, wanted, min(1., 28./max(.001, delta)))
            max_wrist_delta = max(max_wrist_delta, min(28., delta))
            max_grip_error = max(max_grip_error, error)
    bones = rig.components(pose)
    for marker, target in (("ik_hand_r", "hand_r"), ("ik_hand_l", "hand_l"),
                           ("ik_hand_gun", "hand_r"), ("ik_foot_r", "foot_r"), ("ik_foot_l", "foot_l")):
        parent_pose = bones[rig.parents[marker]]
        pose[marker]["p"] = rig.rotate(rig.inv(parent_pose["q"]), rig.sub(bones[target]["p"], parent_pose["p"]))
        pose[marker]["q"] = rig.qmul(rig.inv(parent_pose["q"]), bones[target]["q"])
    frames.append(pose)
    axe_keys.append((position, rotation))

exec(source[source.index("def duplicate_or_load"):source.index("hit_p, hit_q = axe_keys[impact]")])
assert assets.save_loaded_asset(clip, False)
assert assets.save_loaded_asset(sequence, False)
eye, focus = V(290, 220, 155), V(0, 50, 100)
editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, focus))
assert levels.save_current_level()
if "-run=pythonscript" not in u.SystemLibrary.get_command_line().lower():
    assert sequencer.open_level_sequence(sequence)
    sequencer.set_current_time(impact)
    sequencer.force_update()
print("ABRAEUMER_SAVED", clip.get_path_name(), sequence.get_path_name(), "max grip error cm", max_grip_error, "max wrist delta degrees", max_wrist_delta)
