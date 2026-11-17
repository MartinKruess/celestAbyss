"""Separate in-place derivative; preserve all source poses and root height/rotation."""
import json
from pathlib import Path
import unreal
src=unreal.load_asset('/Game/Combat/Animations/Candidates/Mixamo20261029/A_Mixamo_Stand_To_Roll');assert src
path='/Game/Combat/Animations/Prototypes/A_BoundShot_Roll_InPlace'
assert not unreal.EditorAssetLibrary.does_asset_exist(path),'Refuse to overwrite an existing reviewed derivative'
clip=unreal.EditorAssetLibrary.duplicate_asset(src.get_path_name(),path);assert clip
model=src.get_editor_property('data_model_interface');fps=model.get_frame_rate();rate=fps.numerator/fps.denominator
count=round(src.get_play_length()*rate)+1
poses=[unreal.AnimPoseExtensions.get_anim_pose_at_time(src,i/rate,unreal.AnimPoseEvaluationOptions()) for i in range(count)]
roots=[unreal.AnimPoseExtensions.get_bone_pose(p,'root',unreal.AnimPoseSpaces.LOCAL) for p in poses]
ctrl=clip.get_editor_property('controller');ctrl.open_bracket('Separate roll from authoritative capsule travel',False)
try:
 assert ctrl.set_bone_track_keys('root',[unreal.Vector(roots[0].translation.x,roots[0].translation.y,t.translation.z) for t in roots],[t.rotation for t in roots],[t.scale3d for t in roots],False)
finally:ctrl.close_bracket(False)
clip.set_editor_property('enable_root_motion',False);assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
# Check every bone: only root horizontal translation may differ.
worst=0
for i,pose in enumerate(poses):
 out=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,i/rate,unreal.AnimPoseEvaluationOptions())
 for bone in model.get_bone_track_names():
  a=unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.LOCAL);b=unreal.AnimPoseExtensions.get_bone_pose(out,bone,unreal.AnimPoseSpaces.LOCAL)
  if str(bone)=='root':assert abs(b.translation.x-roots[0].translation.x)<.001 and abs(b.translation.y-roots[0].translation.y)<.001;assert abs(a.translation.z-b.translation.z)<.001
  else:assert (a.translation-b.translation).length()<.001
  assert abs(abs(sum(getattr(a.rotation,k)*getattr(b.rotation,k) for k in ('x','y','z','w')))-1)<.0001
Path('D:/Projects/celestAbyss/tmp/bound-shot-roll-derivative.json').write_text(json.dumps({'asset':clip.get_path_name(),'skeleton':clip.get_skeleton().get_path_name(),'seconds':clip.get_play_length(),'frames':count,'allLocalPosesPreservedExceptRootXY':True,'visualReview':'pending'},indent=2))
