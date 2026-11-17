import unreal,json
from pathlib import Path
root=Path(__file__).resolve().parent.parent
clip=unreal.load_asset('/Game/Combat/Animations/Adventurer/Drafts/A_Adventurer_WhirlingBlade_Assembly_Draft')
rows=[]
for i in range(0,161,10):
 p=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,i/60.,unreal.AnimPoseEvaluationOptions())
 rows.append(dict(frame=i,**{n:list(unreal.AnimPoseExtensions.get_bone_pose(p,n,unreal.AnimPoseSpaces.WORLD).translation.to_tuple()) for n in ['root','pelvis','thigh_l','thigh_r','calf_l','calf_r','foot_l','foot_r','ball_l','ball_r']}))
(root/'tmp/adventurer-foot-slide.json').write_text(json.dumps(rows,indent=2))
