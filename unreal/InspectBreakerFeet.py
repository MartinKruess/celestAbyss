import unreal,json
from pathlib import Path
rows=[]
for name in ['A_SwordShield_Attack_Quinn','A_SwordShield_Slash_Quinn']:
 clip=unreal.load_asset('/Game/Weapon_Shield_Animations/Animations/Downloads/'+name)
 row={'name':name,'samples':[]}
 for phase in [0,.2,.4,.6,.8,1]:
  pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.get_play_length()*phase,unreal.AnimPoseEvaluationOptions())
  row['samples'].append({b:list(unreal.AnimPoseExtensions.get_bone_pose(pose,b,unreal.AnimPoseSpaces.WORLD).translation.to_tuple()) for b in ['foot_l','foot_r','ik_foot_l','ik_foot_r','root','pelvis']})
 rows.append(row)
Path('D:/Projects/celestAbyss/tmp/breaker-feet.json').write_text(json.dumps(rows,indent=2))
unreal.SystemLibrary.quit_editor()
