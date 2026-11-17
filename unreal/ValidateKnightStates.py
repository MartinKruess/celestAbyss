import unreal,json,math
from pathlib import Path
root=Path('D:/Projects/celestAbyss');rows=json.loads((root/'tmp/knight-four-states.json').read_text());report=[]
for row in rows:
 clip=unreal.load_asset(row['asset']);assert clip and clip.get_play_length()>0;error=0
 for phase in [0,.25,.5,.75,1]:
  pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,phase*clip.get_play_length(),unreal.AnimPoseEvaluationOptions())
  for side in ['l','r']:
   foot=unreal.AnimPoseExtensions.get_bone_pose(pose,'foot_'+side,unreal.AnimPoseSpaces.WORLD).translation
   marker=unreal.AnimPoseExtensions.get_bone_pose(pose,'ik_foot_'+side,unreal.AnimPoseSpaces.WORLD).translation
   error=max(error,(foot-marker).length())
 assert math.isfinite(error) and error<.3,(row['state'],error)
 sample=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,0.,unreal.AnimPoseEvaluationOptions())
 axis=unreal.AnimPoseExtensions.get_bone_pose(sample,'index_01_r',unreal.AnimPoseSpaces.WORLD).translation-unreal.AnimPoseExtensions.get_bone_pose(sample,'pinky_01_r',unreal.AnimPoseSpaces.WORLD).translation
 report.append(dict(state=row['state'],maxFootMarkerErrorCm=error,swordAxis=list(axis.to_tuple())))
(root/'tmp/knight-state-pose-diagnostics.json').write_text(json.dumps(report,indent=2))
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);assert levels.load_level('/Game/Combat/Previews/L_KnightStatesGripReview')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
figures=[a for a in actors if isinstance(a,unreal.SkeletalMeshActor)]
assert len(figures)==4,len(figures)
weapons=[a for a in actors if isinstance(a,unreal.StaticMeshActor) and 'SM_Knight' in a.get_actor_label()];assert len(weapons)==8
for a in figures:
 m=a.skeletal_mesh_component;data=m.get_editor_property('animation_data');assert data.get_editor_property('anim_to_play')
for a in weapons:
 parent=a.get_editor_property('root_component').get_attach_parent();assert isinstance(parent,unreal.SkeletalMeshComponent)
(root/'tmp/knight-state-validation.json').write_text(json.dumps(dict(poses=report,figures=len(figures),weapons=len(weapons),persistentLevelReload=True),indent=2))
unreal.SystemLibrary.quit_editor()
