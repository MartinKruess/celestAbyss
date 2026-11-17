"""Remove first segment's horizontal root travel, preserve remaining segments."""
import hashlib,json,math,shutil,time
from pathlib import Path
import unreal
root=Path(__file__).resolve().parent.parent
project=Path(unreal.Paths.project_dir()).resolve()
assert project==root/'tmp/DownloadedAnimationReview'
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
folder=root/'unreal/AnimationWork/Adventurer'
assembly=json.loads((folder/'whirling-blade-assembly.json').read_text())
asset=assembly['asset'];clip=unreal.load_asset(asset);assert clip
assert asset not in [p.get_path_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()],'Save manual changes before editing'
file=project/'Content'/(asset.replace('/Game/','')+'.uasset')
backup=folder/('BeforeFirstInPlace-'+str(time.time_ns()));backup.mkdir(parents=True)
shutil.copy2(file,backup/file.name)
fps=assembly['fps'];count=unreal.AnimationLibrary.get_num_frames(clip);end=assembly['segments'][0]['endFrame']
options=unreal.AnimPoseEvaluationOptions();options.set_editor_property('evaluate_curves',False);options.set_editor_property('should_retarget',False)
bones=clip.get_editor_property('data_model_interface').get_bone_track_names()
frames=[]
for i in range(count+1):
    p=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,i/fps,options)
    frames.append({str(n):unreal.AnimPoseExtensions.get_bone_pose(p,n,unreal.AnimPoseSpaces.LOCAL) for n in bones})
roots=[f['root'] for f in frames];start=roots[0].translation
travel=max(math.hypot(t.translation.x-start.x,t.translation.y-start.y) for t in roots[:end])
assert travel>.01,'No root travel detected; inspect pelvis before choosing another correction'
positions=[unreal.Vector(start.x,start.y,t.translation.z) if i<end else t.translation for i,t in enumerate(roots)]
ctl=clip.get_editor_property('controller');ctl.open_bracket('First Combo1 segment in place only',False)
try:assert ctl.set_bone_track_keys('root',positions,[t.rotation for t in roots],[t.scale3d for t in roots],False)
finally:ctl.close_bracket(False)
max_xy=max_height=max_other=max_later=max_rotation=0.
for i,before in enumerate(frames):
    p=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,i/fps,options)
    for bone,old in before.items():
        new=unreal.AnimPoseExtensions.get_bone_pose(p,bone,unreal.AnimPoseSpaces.LOCAL)
        delta=(new.translation-old.translation).length()
        if bone=='root' and i<end:
            max_xy=max(max_xy,math.hypot(new.translation.x-start.x,new.translation.y-start.y))
            max_height=max(max_height,abs(new.translation.z-old.translation.z))
        else:max_other=max(max_other,delta)
        if i>=end:max_later=max(max_later,delta)
        dot=abs(sum(x*y for x,y in zip(new.rotation.to_tuple(),old.rotation.to_tuple())))
        max_rotation=max(max_rotation,1-min(1.,dot))
        assert max(abs(x-y) for x,y in zip(new.scale3d.to_tuple(),old.scale3d.to_tuple()))<.0001
assert max(max_xy,max_height,max_other,max_later)<.01
assert max_rotation<.00001
assert abs(clip.get_play_length()-assembly['seconds'])<.001
for source,digest in assembly['sourceHashes'].items():assert hashlib.sha256(Path(source).read_bytes()).hexdigest()==digest
unreal.EditorAssetLibrary.set_metadata_tag(clip,'Celest.FirstSegmentInPlace','Frames 0-279: root XY fixed; height, rotation, other bones and subsequent segments preserved')
assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
report=dict(asset=asset,backup=str(backup),firstSegmentFrames=[0,end-1],beforeHorizontalTravelCm=travel,afterHorizontalTravelCm=max_xy,maxHeightChangeCm=max_height,maxOtherPositionChangeCm=max_other,maxLaterSegmentPositionChangeCm=max_later,maxRotationDotError=max_rotation,seconds=clip.get_play_length())
(folder/'whirling-blade-first-in-place.json').write_text(json.dumps(report,indent=2)+'\n')
unreal.log('[AdventurerFirstInPlace] '+json.dumps(report))
