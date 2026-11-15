"""Extend the planted hold of the approved skill 227 preview."""
from pathlib import Path
import json
import math
import unreal as u

root = Path(__file__).resolve().parent.parent
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/DownloadedAnimationReview"
folder = "/Game/Combat/Animations/CrystalGreataxe/Skill227BladeUpDown/"
suffix = "DemonischeSchockwelle_SchneidenSenkrecht"
seq_editor = u.LevelSequenceEditorBlueprintLibrary
seq = u.load_asset(folder + "LS_" + suffix)
clip = u.load_asset(folder + "A_" + suffix)
assert seq and clip and seq_editor.open_level_sequence(seq)
report = root / "unreal/AnimationWork/CrystalGreataxe/DemonicShockwave/review-schneiden-senkrecht.json"
data = json.loads(report.read_text())
assert "plantedHoldThroughFrame" not in data
end, hold_pose, hold_end = 114, 85, 95

def source_frame(frame):
    if frame <= hold_pose:
        return frame
    return hold_pose + max(0, frame - hold_end) * (end - hold_pose) / (end - hold_end)

options = u.AnimPoseEvaluationOptions()
options.set_editor_property("should_retarget", False)
poses = [u.AnimPoseExtensions.get_anim_pose_at_time(clip, source_frame(f)/60., options)
         for f in range(end+1)]
ctl = clip.get_editor_property("controller")
bones = clip.get_editor_property("data_model_interface").get_bone_track_names()
ctl.open_bracket("Hold planted axe through shockwave release", False)
try:
    for bone in bones:
        transforms = [u.AnimPoseExtensions.get_bone_pose(p,bone,u.AnimPoseSpaces.LOCAL) for p in poses]
        assert ctl.set_bone_track_keys(bone, [t.translation for t in transforms],
                                       [t.rotation for t in transforms], [t.scale3d for t in transforms], False), bone
finally:
    ctl.close_bracket(False)

axe, = [b for b in seq.get_bindings() if str(b.get_display_name()) == "227 Crystal greataxe"]
section, = axe.get_tracks()[0].get_sections()
for channel in list(section.get_all_channels())[:6]:
    keys = channel.get_keys()
    assert len(keys) == end+1
    old = [key.get_value() for key in keys]
    for f in range(hold_pose+1,end+1):
        t = source_frame(f)
        a, b = math.floor(t), math.ceil(t)
        keys[f].set_value(old[a]+(old[b]-old[a])*(t-a))
    assert abs(keys[hold_end].get_value()-keys[hold_pose].get_value()) < .00001

assert u.EditorAssetLibrary.save_loaded_asset(clip, False)
assert u.EditorAssetLibrary.save_loaded_asset(seq, False)
data["plantedHoldThroughFrame"] = hold_end
data["recoveryFrames"] = [hold_end+1,end]
report.write_text(json.dumps(data, indent=2)+"\n")
seq_editor.set_current_time(93)
seq_editor.force_update()
u.log("BUTCHER_227_PLANTED_HOLD_SAVED")
