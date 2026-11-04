"""Repair only foot IK marker tracks; preserve all authored body tracks."""
import importlib.util,json,shutil
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==root/'tmp/DownloadedAnimationReview'
import types
rig=types.ModuleType('rig')
rig_source=(root/'unreal/GestureRig.py').read_text().replace('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle','/Game/Weapon_Shield_Animations/Animations/Downloads/A_SwordShield_Attack_Quinn')
exec(compile(rig_source,'GestureRig.py','exec'),rig.__dict__)
backup=root/'unreal/AnimationWork/Shield/KnightDraftBeforeFootIK-20261103';backup.mkdir(parents=True,exist_ok=True)
report=[]
for name in ['A_Knight_Idle_Draft','A_Knight_Prepare_Draft','A_Knight_Ready_Draft','A_Knight_Fight_Draft']:
 path='/Game/Combat/Animations/Knight/Drafts/'+name
 file=Path(unreal.Paths.project_content_dir())/'Combat/Animations/Knight/Drafts'/(name+'.uasset')
 if not (backup/file.name).exists():shutil.copy2(file,backup/file.name)
 clip=unreal.load_asset(path);count=unreal.AnimationLibrary.get_num_frames(clip)
 frames=[];before=[];max_before=0.
 for i in range(count+1):
  pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.get_play_length()*i/count,unreal.AnimPoseEvaluationOptions())
  world={b:rig.packed(unreal.AnimPoseExtensions.get_bone_pose(pose,b,unreal.AnimPoseSpaces.WORLD)) for b in rig.names}
  before.append(world);frame={}
  for side in ['l','r']:
   marker='ik_foot_'+side;bone='foot_'+side;parent=world[rig.parents[marker]];target=world[bone]
   max_before=max(max_before,rig.length(rig.sub(world[marker]['p'],target['p'])))
   frame[marker]={'p':rig.rotate(rig.inv(parent['q']),rig.sub(target['p'],parent['p'])),'q':rig.qmul(rig.inv(parent['q']),target['q']),'s':(1,1,1)}
  frames.append(frame)
 controller=clip.get_editor_property('controller');controller.open_bracket('Match foot IK markers to authored feet',False)
 try:
  tracks={str(n) for n in clip.get_editor_property('data_model_interface').get_bone_track_names()}
  for marker in ['ik_foot_l','ik_foot_r']:
   if marker not in tracks:controller.add_bone_curve(marker,False)
   assert controller.set_bone_track_keys(marker,[unreal.Vector(*f[marker]['p']) for f in frames],[unreal.Quat(*f[marker]['q']) for f in frames],[unreal.Vector(1,1,1) for f in frames],False)
 finally:controller.close_bracket(False)
 assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
 after_error=0.;body_error=0.
 for i in range(count+1):
  pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.get_play_length()*i/count,unreal.AnimPoseEvaluationOptions())
  for b in rig.names:
   pos=tuple(unreal.AnimPoseExtensions.get_bone_pose(pose,b,unreal.AnimPoseSpaces.WORLD).translation.to_tuple())
   if b in ['ik_foot_l','ik_foot_r']:after_error=max(after_error,rig.length(rig.sub(pos,before[i][b[3:]]['p'])))
   else:body_error=max(body_error,rig.length(rig.sub(pos,before[i][b]['p'])))
 assert after_error<.3,(name,after_error)
 # Only marker controller tracks were edited; record compressed-pose differences separately.
 report.append(dict(asset=path,frames=count,maxMarkerErrorBefore=max_before,maxMarkerErrorAfter=after_error,maxBodyPositionChange=body_error))
(root/'unreal/AnimationWork/Shield/knight-state-foot-ik-20261103.json').write_text(json.dumps(report,indent=2))
unreal.SystemLibrary.quit_editor()
