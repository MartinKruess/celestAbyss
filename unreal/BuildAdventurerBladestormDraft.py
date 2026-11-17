"""Concatenate three complete Quinn clips, without trimming or blending."""
import hashlib
import json
import math
from pathlib import Path
import unreal

root=Path(__file__).resolve().parent.parent
assert Path(unreal.Paths.project_dir()).resolve()==root/'tmp/DownloadedAnimationReview'
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
names=['A_Standing_Melee_Combo_Attack_Ver_1','A_Standing_Melee_Attack_Backhand','A_Standing_Melee_Attack_360_High']
sources=[unreal.load_asset('/Game/Combat/Animations/Adventurer/Candidates/'+n) for n in names]
assert all(sources)
assert all(s.get_skeleton()==sources[0].get_skeleton() for s in sources)
path='/Game/Combat/Animations/Adventurer/Drafts/A_Adventurer_WhirlingBlade_Assembly_Draft'
existing=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
assert not existing or not unreal.EditorAssetLibrary.get_metadata_tag(existing,'Celest.SkillNumber'),'Preserve completed draft before rebuilding'
fps=60
options=unreal.AnimPoseEvaluationOptions()
options.set_editor_property('should_retarget',False)
poses=[];segments=[];hashes={}
for index,source in enumerate(sources):
    file=Path(unreal.Paths.project_content_dir())/(source.get_path_name().split('.')[0].replace('/Game/','')+'.uasset')
    hashes[str(file)]=hashlib.sha256(file.read_bytes()).hexdigest()
    count=round(source.get_play_length()*fps)
    start=len(poses)
    # Each clip occupies its full duration; the boundary key is the next clip's start.
    for frame in range(count+(1 if index==len(sources)-1 else 0)):
        poses.append(unreal.AnimPoseExtensions.get_anim_pose_at_time(source,min(frame/fps,source.get_play_length()),options))
    segments.append(dict(source=source.get_path_name(),startFrame=start,endFrame=start+count,startSeconds=start/fps,endSeconds=(start+count)/fps,sourceFrames=count))
bones=unreal.AnimPoseExtensions.get_bone_names(poses[0])
clip=existing or unreal.EditorAssetLibrary.duplicate_asset(sources[0].get_path_name(),path)
assert clip
# Evaluated bone transforms already contain any source transform layers.
for kind in [unreal.RawCurveTrackTypes.RCT_TRANSFORM,unreal.RawCurveTrackTypes.RCT_FLOAT]:
    for curve in unreal.AnimationLibrary.get_animation_curve_names(clip,kind):
        unreal.AnimationLibrary.remove_curve(clip,curve,False)
ctl=clip.get_editor_property('controller')
rate=clip.get_editor_property('platform_target_frame_rate');rate.set_editor_property('default',unreal.FrameRate(fps,1))
ctl.open_bracket('Complete Combo1 + Backhand + 360 High assembly, no blending',False)
try:
    ctl.set_frame_rate(unreal.FrameRate(fps,1),False)
    ctl.set_number_of_frames(unreal.FrameNumber(len(poses)-1),False)
    tracks={str(n).lower() for n in clip.get_editor_property('data_model_interface').get_bone_track_names()}
    for bone in bones:
        transforms=[unreal.AnimPoseExtensions.get_bone_pose(p,bone,unreal.AnimPoseSpaces.LOCAL) for p in poses]
        for t in transforms:
            assert all(math.isfinite(v) for v in (*t.translation.to_tuple(),*t.rotation.to_tuple(),*t.scale3d.to_tuple()))
        if str(bone).lower() not in tracks:ctl.add_bone_curve(bone,False)
        assert ctl.set_bone_track_keys(bone,[t.translation for t in transforms],[t.rotation for t in transforms],[t.scale3d for t in transforms],False),str(bone)
finally:
    ctl.close_bracket(False)
unreal.EditorAssetLibrary.set_metadata_tag(clip,'Celest.SkillNumber','126')
unreal.EditorAssetLibrary.set_metadata_tag(clip,'Celest.Status','Raw full-clip assembly; transitions and hands pending; no gameplay binding')
assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
assert abs(clip.get_play_length()-(len(poses)-1)/fps)<.001
# Verify representative saved poses at both sides of each join and within each clip.
translation_error=0.;rotation_dot_error=0.
checks=set([0,len(poses)-1])
for seg in segments:
    checks.update([seg['startFrame'],(seg['startFrame']+seg['endFrame'])//2,seg['endFrame']-1])
for frame in sorted(checks):
    actual=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,frame/fps,options)
    for bone in bones:
        a=unreal.AnimPoseExtensions.get_bone_pose(actual,bone,unreal.AnimPoseSpaces.LOCAL)
        b=unreal.AnimPoseExtensions.get_bone_pose(poses[frame],bone,unreal.AnimPoseSpaces.LOCAL)
        translation_error=max(translation_error,max(abs(x-y) for x,y in zip(a.translation.to_tuple(),b.translation.to_tuple())))
        rotation_dot_error=max(rotation_dot_error,1-abs(sum(x*y for x,y in zip(a.rotation.to_tuple(),b.rotation.to_tuple()))))
assert translation_error<.05,translation_error
assert rotation_dot_error<.001,rotation_dot_error
for file,digest in hashes.items():assert hashlib.sha256(Path(file).read_bytes()).hexdigest()==digest
report=dict(asset=path,skillNumber=126,fps=fps,frames=len(poses)-1,seconds=clip.get_play_length(),segments=segments,sourceHashes=hashes,savedTranslationErrorCm=translation_error,savedRotationDotError=rotation_dot_error,checkedFrames=sorted(checks),status='full clips in sequence; no trimming, blending, hand correction or gameplay binding')
out=root/'unreal/AnimationWork/Adventurer';out.mkdir(parents=True,exist_ok=True)
(out/'whirling-blade-assembly.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
assert unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([clip])
unreal.log('[AdventurerAssembly] READY '+str(report['seconds'])+' seconds; '+str(report['frames'])+' frames.')
