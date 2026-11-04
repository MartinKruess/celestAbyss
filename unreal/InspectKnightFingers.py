import unreal,json
from pathlib import Path
out={}
for state in ['Ready','Fight']:
 clip=unreal.load_asset('/Game/Combat/Animations/Knight/Drafts/A_Knight_'+state+'_GripReview')
 pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,0.,unreal.AnimPoseEvaluationOptions())
 curves=[str(n) for n in unreal.AnimationLibrary.get_animation_curve_names(clip,unreal.RawCurveTrackTypes.RCT_TRANSFORM)]
 row={'curves':curves,'bones':{}}
 for finger in ['index','middle','ring','pinky','thumb']:
  for i in [1,2,3]:
   b=f'{finger}_{i:02d}_r';t=unreal.AnimPoseExtensions.get_bone_pose(pose,b,unreal.AnimPoseSpaces.LOCAL)
   row['bones'][b]={'rot':list(t.rotation.rotator().to_tuple()),'p':list(t.translation.to_tuple())}
   if b in curves:
    times,values=unreal.AnimationLibrary.get_transformation_keys(clip,b)
    row['bones'][b]['layer']=[{'time':tm,'rot':list(v.rotation.rotator().to_tuple())} for tm,v in zip(times,values)]
 out[state]=row
Path('D:/Projects/celestAbyss/tmp/knight-fingers-current.json').write_text(json.dumps(out,indent=2))
