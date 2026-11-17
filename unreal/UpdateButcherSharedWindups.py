"""Apply the approved pommel grip and deeper wind-up to the two shared axe clips."""
import ast
import json
import math
from pathlib import Path
import shutil
import time
import types

import unreal as u

root = Path(__file__).resolve().parents[1]
project = root / "tmp/DownloadedAnimationReview"
assert Path(u.Paths.project_dir()).resolve() == project
assets = u.EditorAssetLibrary
rig = types.ModuleType("greataxe_rig")
rig.math = math
for name in ("GestureRig.py", "BuildGreataxeSchmetterschlag.py"):
    tree = ast.parse((root / "unreal" / name).read_text(encoding="utf-8"))
    functions = [node for node in tree.body if isinstance(node, ast.FunctionDef)
                 and (name == "GestureRig.py" or node.name == "solve_arm")]
    exec(compile(ast.Module(body=functions, type_ignores=[]), name, "exec"), rig.__dict__)
rig.rig = rig

V, Q = u.Vector, u.Quat
options = u.AnimPoseEvaluationOptions()
options.set_editor_property("should_retarget", False)
mesh = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
component = u.new_object(u.SkeletalMeshComponent)
component.set_skeletal_mesh_asset(mesh)
backup = root / "tmp" / f"ButcherWindupsBefore-{time.time_ns()}"
frame_unit = u.MovieSceneTimeUnit.DISPLAY_RATE


def smooth(t):
    t = min(1., max(0., t))
    return t*t*(3.-2.*t)


def apply(name, label, hold, degrees, lift):
    report_path = root / "unreal/AnimationWork/CrystalGreataxe" / name / "review.json"
    report = json.loads(report_path.read_text())
    if "sharedDeepWindup" in report:
        u.log(f"BUTCHER_WINDUP_ALREADY_APPLIED {name}")
        return
    clip = u.load_asset(report["clip"])
    seq = u.load_asset(report["sequence"])
    assert clip and seq
    binding = next(b for b in seq.get_bindings() if b.get_name() == label)
    channels = binding.get_tracks()[0].get_sections()[0].get_all_channels()
    keys = [{k.get_time(frame_unit).frame_number.value: k for k in c.get_keys()} for c in channels]
    frames = range(report["frames"] + 1)
    assert all(all(f in k for f in frames) for k in keys[:6])
    tracks = [str(n) for n in clip.get_editor_property("data_model_interface").get_bone_track_names()]
    sample = u.AnimPoseExtensions.get_anim_pose_at_time(clip, 0., options)
    rig.names = [str(n) for n in u.AnimPoseExtensions.get_bone_names(sample)]
    rig.parents = {n: str(component.get_parent_bone(n)) for n in rig.names}
    changes = {}
    poses = []
    worst = 0.
    for f in frames:
        sample = u.AnimPoseExtensions.get_anim_pose_at_time(clip, f / report["fps"], options)
        pose = {n: rig.packed(u.AnimPoseExtensions.get_bone_pose(sample, n, u.AnimPoseSpaces.LOCAL))
                for n in rig.names}
        poses.append(pose)
        weight = smooth((f-17)/11) * smooth((38-f)/(38-hold))
        if not weight:
            continue
        old = [k[f].get_value() for k in keys[:6]]
        p = tuple(old[:3])
        q = u.Rotator(old[4], old[5], old[3]).quaternion().to_tuple()
        new_q = rig.qmul(rig.axisq((1, 0, 0), math.radians(degrees*weight)), q)
        new_p = rig.add(p, (0., 0., lift*weight))
        c = rig.components(pose)
        grip = {side: rig.rotate(rig.inv(q), rig.sub(c["hand_"+side]["p"], p)) for side in "rl"}
        for side, other in (("r", "l"), ("l", "r")):
            hand = c["hand_"+side]
            pole = rig.sub(c["lowerarm_"+side]["p"], c["upperarm_"+side]["p"])
            slide = (8. if grip[side][2] > grip[other][2] else 3.) * weight
            local_grip = rig.add(grip[side], (0., 0., -slide))
            target = rig.add(new_p, rig.rotate(new_q, local_grip))
            wrist = rig.qmul(new_q, rig.qmul(rig.inv(q), hand["q"]))
            worst = max(worst, rig.solve_arm(pose, side, target, wrist, pole))
        c = rig.components(pose)
        for marker, target in (("ik_hand_r", "hand_r"), ("ik_hand_l", "hand_l"), ("ik_hand_gun", "hand_r")):
            parent = c[rig.parents[marker]]
            pose[marker]["p"] = rig.rotate(rig.inv(parent["q"]), rig.sub(c[target]["p"], parent["p"]))
            pose[marker]["q"] = rig.qmul(rig.inv(parent["q"]), c[target]["q"])
        rotation = Q(*new_q).rotator()
        angles = (rotation.roll, rotation.pitch, rotation.yaw)
        angles = tuple(a + 360. * round((b-a)/360.) for a, b in zip(angles, old[3:]))
        changes[f] = (*new_p, *angles)
    assert worst < 1., (name, worst)

    for path in (report["clip"], report["sequence"]):
        relative = Path(path.split(".")[0].removeprefix("/Game/") + ".uasset")
        dest = backup / relative
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(project / "Content" / relative, dest)
    changed_bones = {f"{bone}_{side}" for bone in ("upperarm", "lowerarm", "hand", "ik_hand") for side in "rl"} | {"ik_hand_gun"}
    assert changed_bones <= set(tracks)
    ctl = clip.get_editor_property("controller")
    ctl.open_bracket("Tieferes Ausholen", False)
    try:
        for bone in tracks:
            if bone not in changed_bones:
                continue
            transforms = [pose[bone] for pose in poses]
            assert ctl.set_bone_track_keys(bone, [V(*t["p"]) for t in transforms],
                [Q(*t["q"]) for t in transforms], [V(*t["s"]) for t in transforms], False), bone
    finally:
        ctl.close_bracket(False)
    for frame, values in changes.items():
        for channel_keys, value in zip(keys, values):
            channel_keys[frame].set_value(value)
    assert assets.save_loaded_asset(clip, False)
    assert assets.save_loaded_asset(seq, False)
    report["sharedDeepWindup"] = {"frames": [min(changes), max(changes)], "peakHoldThroughFrame": hold,
        "axeRotationDegrees": degrees, "axeLiftCm": lift, "maxGripErrorCm": worst}
    report_path.write_text(json.dumps(report, indent=2) + "\n")
    u.log(f"BUTCHER_WINDUP_SAVED {name} frames {min(changes)}–{max(changes)} grip error {worst:.3f} cm")


apply("Schmetterschlag", "96 Kristallaxt", 30, 35., 5.)
apply("Erdbrecher", "39 Kristallaxt", 28, 29., 4.)

