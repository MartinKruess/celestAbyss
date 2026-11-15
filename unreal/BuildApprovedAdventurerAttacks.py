import unreal as u
from math import floor
lib=u.EditorAssetLibrary
base='/Game/Combat/Animations/Adventurer/'
pack='/Game/SimpleGreatSwordAnim/Animations/Attack/'
idle=u.load_asset(base+'Stances/A_Adventurer_Fight_SwordPose')
opts=u.AnimPoseEvaluationOptions()
opts.set_editor_property('should_retarget',False)
for number,source,last in [(106,pack+'Charge_Attack/Charge_Attack_A/AS_GS_Charge_Attack_A',120),(251,pack+'Attack_B/AS_GS_Attack_B_01',None)]:
    src=u.load_asset(source)
    path=base+f'Candidates/A_Adventurer_{number}_Game'
    clip=lib.duplicate_asset(idle.get_path_name(),path) if not lib.does_asset_exist(path) else u.load_asset(path)
    count=last or floor(src.get_play_length()*60)
    poses=[u.AnimPoseExtensions.get_anim_pose_at_time(src,i/60,opts) for i in range(count+1)]
    model=clip.get_editor_property('data_model_interface')
    ctl=clip.get_editor_property('controller')
    for kind in (u.RawCurveTrackTypes.RCT_TRANSFORM,u.RawCurveTrackTypes.RCT_FLOAT):
        for curve in u.AnimationLibrary.get_animation_curve_names(clip,kind):
            u.AnimationLibrary.remove_curve(clip,curve,False)
    ctl.open_bracket('Bake reviewed attack onto project skeleton',False)
    try:
        ctl.set_frame_rate(u.FrameRate(60,1),False)
        ctl.set_number_of_frames(u.FrameNumber(count),False)
        source_bones={str(b) for b in u.AnimPoseExtensions.get_bone_names(poses[0])}
        for bone in model.get_bone_track_names():
            if str(bone) not in source_bones:
                continue
            keys=[u.AnimPoseExtensions.get_bone_pose(p,bone,u.AnimPoseSpaces.LOCAL) for p in poses]
            if str(bone)=='root':
                positions=[u.Vector(0,0,k.translation.z) for k in keys]
            else:
                positions=[k.translation for k in keys]
            assert ctl.set_bone_track_keys(bone,positions,[k.rotation for k in keys],[k.scale3d for k in keys],False),str(bone)
    finally:
        ctl.close_bracket(False)
    assert abs(clip.get_play_length()-count/60)<.01
    assert lib.save_loaded_asset(clip,False)
    u.log(f'ADVENTURER_GAME_ASSET {number} {count}')
