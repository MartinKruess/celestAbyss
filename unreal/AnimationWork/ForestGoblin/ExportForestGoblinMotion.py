"""Sample the existing humanoid clips for BuildForestGoblinRig.py."""

import json
import os
from pathlib import Path

import unreal as u


BASE = "/Game/Characters/Mannequins/Anims/Unarmed/"
SOURCES = {
    "Idle": BASE + "MM_Idle",
    "Walk": BASE + "Walk/MF_Unarmed_Walk_Fwd",
    "Jog": BASE + "Jog/MF_Unarmed_Jog_Fwd",
    "Attack": BASE + "Attack/MM_Attack_01",
}


def sample_clip(path):
    clip = u.load_asset(path)
    assert isinstance(clip, u.AnimSequence), path
    duration = clip.get_play_length()
    intervals = max(2, round(duration * 30))
    options = u.AnimPoseEvaluationOptions()
    options.set_editor_property("should_retarget", False)
    reference = u.AnimPoseExtensions.get_anim_pose_at_time(clip, 0.0, options)
    animated = [str(name) for name in u.AnimPoseExtensions.get_bone_names(reference)]
    joints = ("clavicle", "upperarm", "lowerarm", "hand", "thigh", "calf", "foot", "ball")
    kept = {"root", "pelvis", "neck_01", "head", "spine_01", "spine_02", "spine_03"}
    kept.update(f"{joint}_{side}" for joint in joints for side in ("l", "r"))
    bones = [name for name in animated if name in kept]

    frames = []
    for i in range(intervals + 1):
        pose = u.AnimPoseExtensions.get_anim_pose_at_time(clip, duration * i / intervals, options)
        frame = {}
        for bone in bones:
            transform = u.AnimPoseExtensions.get_bone_pose(pose, bone, u.AnimPoseSpaces.WORLD)
            p, q = transform.translation, transform.rotation
            frame[bone] = [p.x, p.y, p.z, q.x, q.y, q.z, q.w]
        frames.append(frame)
    return dict(path=path, duration=duration, frames=frames)


out = Path(os.environ["CELEST_GOBLIN_MOTION_JSON"])
out.write_text(json.dumps({name: sample_clip(path) for name, path in SOURCES.items()}), encoding="utf-8")
u.log("GOBLIN_MOTION_EXPORTED")
