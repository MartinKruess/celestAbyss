import json
from pathlib import Path
import unreal
rows=[]
for name in ('Stand_To_Roll','roll_forward'):
 clip=unreal.load_asset('/Game/Combat/Animations/Candidates/Mixamo20261029/A_Mixamo_'+name)
 assert clip
 row={'asset':clip.get_path_name(),'seconds':clip.get_play_length(),'rootMotion':clip.get_editor_property('enable_root_motion'),'samples':[]}
 for t in [0,clip.get_play_length()*.25,clip.get_play_length()*.5,clip.get_play_length()*.75,clip.get_play_length()-.001]:
  pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,t,unreal.AnimPoseEvaluationOptions())
  row['samples'].append({'time':t,'bones':{b:str(unreal.AnimPoseExtensions.get_bone_pose(pose,b,unreal.AnimPoseSpaces.WORLD)) for b in ('root','pelvis','hand_l','hand_r')}})
 rows.append(row)
Path('D:/Projects/celestAbyss/tmp/bound-shot-roll-inspection.json').write_text(json.dumps(rows,indent=2))
unreal.log('[CelestBoundShot] Existing roll clips inspected; no assets changed.')
