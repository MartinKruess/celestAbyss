"""Bake the reviewed Butcher Charge C start, one rotation, and finish at 60 fps."""
from math import ceil
import unreal as u

assets = u.EditorAssetLibrary
attack_path = '/Game/SimpleGreatSwordAnim/Animations/Attack/Charge_Attack/Charge_Attack_C/AS_GS_Charge_Attack_C_'
output = '/Game/Combat/Animations/CrystalGreataxe/Reviewed/A_Butcher_87_ChargeC'
template_path = '/Game/Combat/Animations/CrystalGreataxe/Stances/A_CrystalGreataxe_Fight'
options = u.AnimPoseEvaluationOptions()
options.set_editor_property('should_retarget', False)

segments = [assets.load_asset(attack_path + phase) for phase in ('Start', 'Loop', 'End')]
assert all(segments), 'Missing reviewed Charge C clip'
poses = []
for number, segment in enumerate(segments):
    duration = segment.get_play_length()
    sample_count = ceil(duration * 60)
    last_sample = sample_count + 1 if number == len(segments) - 1 else sample_count
    poses.extend(u.AnimPoseExtensions.get_anim_pose_at_time(segment, min(frame / 60, duration), options)
                 for frame in range(last_sample))

template = assets.load_asset(template_path)
assert template, template_path
clip = assets.load_asset(output) if assets.does_asset_exist(output) else assets.duplicate_asset(template_path, output)
assert clip, output
for kind in (u.RawCurveTrackTypes.RCT_TRANSFORM, u.RawCurveTrackTypes.RCT_FLOAT):
    for curve in u.AnimationLibrary.get_animation_curve_names(clip, kind):
        u.AnimationLibrary.remove_curve(clip, curve, False)

bones = set(u.AnimPoseExtensions.get_bone_names(poses[0]))
model = clip.get_editor_property('data_model_interface')
controller = clip.get_editor_property('controller')
controller.open_bracket('Bake Butcher Charge C', False)
try:
    controller.set_frame_rate(u.FrameRate(60, 1), False)
    controller.set_number_of_frames(u.FrameNumber(len(poses) - 1), False)
    for bone in model.get_bone_track_names():
        if bone not in bones:
            continue
        keys = [u.AnimPoseExtensions.get_bone_pose(pose, bone, u.AnimPoseSpaces.LOCAL) for pose in poses]
        positions = [key.translation for key in keys]
        if str(bone) == 'root':
            positions = [u.Vector(0, 0, position.z) for position in positions]
        assert controller.set_bone_track_keys(
            bone, positions, [key.rotation for key in keys], [key.scale3d for key in keys], False), str(bone)
finally:
    controller.close_bracket(False)
clip.set_editor_property('enable_root_motion', False)
assert abs(clip.get_play_length() - (len(poses)-1) / 60) < .01
assert assets.save_loaded_asset(clip, False)
u.log(f'BUTCHER_87_SAVED {len(poses)-1} frames at 60 fps, segments {[s.get_play_length() for s in segments]}')
