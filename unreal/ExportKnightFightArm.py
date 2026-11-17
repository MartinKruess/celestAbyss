import unreal,json
from pathlib import Path
a=unreal.load_asset('/Game/Combat/Animations/Knight/Candidates/A_Knight_SourceIdle_04')
p=unreal.AnimPoseExtensions.get_anim_pose_at_time(a,0.,unreal.AnimPoseEvaluationOptions())
r={}
for b in ['upperarm_r','lowerarm_r','hand_r']:
 t=unreal.AnimPoseExtensions.get_bone_pose(p,b,unreal.AnimPoseSpaces.LOCAL);r[b]=dict(p=list(t.translation.to_tuple()),q=list(t.rotation.to_tuple()),s=list(t.scale3d.to_tuple()))
Path('D:/Projects/celestAbyss/tmp/knight-fight-arm.json').write_text(json.dumps(r))
unreal.SystemLibrary.quit_editor()
