"""Extract the in-place game hop from the reviewed Deadly Dance sequence."""
import unreal as u

assets = u.EditorAssetLibrary
source = assets.load_asset('/Game/Combat/Previews/DeadlyDanceSearch/A_DeadlyDanceReview')
idle = assets.load_asset('/Game/Combat/Animations/Rogue/Stances/A_Rogue_Fight')
assert source and idle
path = '/Game/Combat/Animations/Rogue/Skills/A_Rogue_DeadlyDanceHop'
clip = assets.load_asset(path) if assets.does_asset_exist(path) else assets.duplicate_asset(idle.get_path_name(), path)
assert clip

fps, start, frames = 60, 36, 16
opts = u.AnimPoseEvaluationOptions()
opts.set_editor_property('should_retarget', False)
opts.set_editor_property('extract_root_motion', False)
local = u.AnimPoseSpaces.LOCAL
poses = [u.AnimPoseExtensions.get_anim_pose_at_time(source, (start + frame) / fps, opts)
         for frame in range(frames + 1)]
rest = u.AnimPoseExtensions.get_anim_pose_at_time(idle, 0, opts)
model = clip.get_editor_property('data_model_interface')
controller = clip.get_editor_property('controller')
for kind in (u.RawCurveTrackTypes.RCT_TRANSFORM, u.RawCurveTrackTypes.RCT_FLOAT):
    for curve in u.AnimationLibrary.get_animation_curve_names(clip, kind):
        u.AnimationLibrary.remove_curve(clip, curve, False)
controller.open_bracket('Extract Deadly Dance hop', False)
try:
    controller.set_frame_rate(u.FrameRate(fps, 1), False)
    controller.set_number_of_frames(u.FrameNumber(frames), False)
    for bone in model.get_bone_track_names():
        if str(bone) == 'root':
            keys = [u.AnimPoseExtensions.get_bone_pose(rest, bone, local)] * (frames + 1)
        else:
            keys = [u.AnimPoseExtensions.get_bone_pose(pose, bone, local) for pose in poses]
        assert controller.set_bone_track_keys(
            bone, [key.translation for key in keys], [key.rotation for key in keys],
            [key.scale3d for key in keys], False), str(bone)
finally:
    controller.close_bracket(False)
clip.set_editor_property('enable_root_motion', False)
assert abs(clip.get_play_length() - frames / fps) < .001
assert assets.save_loaded_asset(clip, False)
u.log(f'DEADLY_DANCE_HOP_SAVED {path} {frames} frames at {fps} fps')
