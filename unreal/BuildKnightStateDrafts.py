"""Separate four knight stance drafts and a persistent four-mannequin review scene."""
import unreal,importlib.util,copy,math,json
from pathlib import Path
root=Path('D:/Projects/celestAbyss');assert Path(unreal.Paths.project_dir()).resolve()==root/'unreal/FrontendApiHost'
spec=importlib.util.spec_from_file_location('rig',root/'unreal/GestureRig.py');r=importlib.util.module_from_spec(spec);spec.loader.exec_module(r)
dest='/Game/Combat/Animations/Knight/Drafts';rows=[]
for state,index in [('Idle',0),('Prepare',1),('Ready',2),('Fight',4)]:
 source=unreal.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle' if not index else '/Game/Combat/Animations/Knight/Candidates/A_Knight_SourceIdle_%02d'%index);assert source
 clip=unreal.load_asset(dest+'/A_Knight_'+state+'_Draft') or unreal.EditorAssetLibrary.duplicate_asset(source.get_path_name(),dest+'/A_Knight_'+state+'_Draft');assert clip
 fps=60;count=round(source.get_play_length()*fps);frames=[]
 for i in range(count+1):
  sample=unreal.AnimPoseExtensions.get_anim_pose_at_time(source,source.get_play_length()*i/count,unreal.AnimPoseEvaluationOptions())
  pose={b:r.packed(unreal.AnimPoseExtensions.get_bone_pose(sample,b,unreal.AnimPoseSpaces.LOCAL)) for b in r.names}
  if state=='Prepare':r.turn(pose,'upperarm_r',r.axisq(r.right,math.radians(70)))
  for marker,bone in [('ik_foot_l','foot_l'),('ik_foot_r','foot_r'),('ik_hand_gun','hand_r'),('ik_hand_r','hand_r'),('ik_hand_l','hand_l')]:
   c=r.components(pose);parent=c[r.parents[marker]];pose[marker]['p']=r.rotate(r.inv(parent['q']),r.sub(c[bone]['p'],parent['p']));pose[marker]['q']=r.qmul(r.inv(parent['q']),c[bone]['q'])
  frames.append(pose)
 ctl=clip.get_editor_property('controller');ctl.open_bracket('Separate knight stance '+state,False)
 try:
  ctl.set_frame_rate(unreal.FrameRate(60,1),False);ctl.set_number_of_frames(unreal.FrameNumber(count),False);tracks={str(n) for n in clip.get_editor_property('data_model_interface').get_bone_track_names()}
  for bone in r.names:
   if bone not in tracks:ctl.add_bone_curve(bone,False)
   assert ctl.set_bone_track_keys(bone,[unreal.Vector(*f[bone]['p']) for f in frames],[unreal.Quat(*f[bone]['q']) for f in frames],[unreal.Vector(*f[bone]['s']) for f in frames],False)
 finally:ctl.close_bracket(False)
 unreal.EditorAssetLibrary.set_metadata_tag(clip,'Celest.Status','Four-state draft; joint visual review pending; not gameplay bound')
 unreal.EditorAssetLibrary.set_metadata_tag(clip,'Celest.SourceAsset',source.get_path_name());unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
 c=r.components(frames[0]);rows.append(dict(state=state,asset=clip.get_path_name(),source=source.get_path_name(),seconds=clip.get_play_length(),frames=count,swordAxis=r.sub(c['index_01_r']['p'],c['pinky_01_r']['p']),rightAxis=r.right))
(root/'tmp/knight-four-states.json').write_text(json.dumps(rows,indent=2))
unreal.SystemLibrary.quit_editor()
