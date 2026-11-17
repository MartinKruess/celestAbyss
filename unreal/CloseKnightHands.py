"""Close only finger tracks around the existing review-scene grips."""
import unreal,json,math,types,shutil
from pathlib import Path
root=Path('D:/Projects/celestAbyss');assert Path(unreal.Paths.project_dir()).resolve()==root/'tmp/DownloadedAnimationReview'
r=types.ModuleType('rig');src=(root/'unreal/GestureRig.py').read_text().replace('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle','/Game/Combat/Animations/Knight/Drafts/A_Knight_Idle_Draft');exec(compile(src,'GestureRig.py','exec'),r.__dict__)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);assert levels.load_level('/Game/Combat/Previews/L_KnightStatesReview')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors();rows=json.loads((root/'tmp/knight-four-states.json').read_text());report=[]
backup=root/'unreal/AnimationWork/Knight/BeforeGripClose-20261103';backup.mkdir(parents=True,exist_ok=True)
for row in rows:
 state=row['state']
 if state=='Idle':continue
 figure=next(a for a in actors if a.get_actor_label().endswith('Knight - '+state));mesh=figure.skeletal_mesh_component;clip=unreal.load_asset(row['asset'])
 file=Path(unreal.Paths.project_content_dir())/(row['asset'].split('.')[0].replace('/Game/','')+'.uasset');shutil.copy2(file,backup/file.name)
 unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,0.)
 sample=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,0.,unreal.AnimPoseEvaluationOptions());pose={b:r.packed(unreal.AnimPoseExtensions.get_bone_pose(sample,b,unreal.AnimPoseSpaces.LOCAL)) for b in r.names};changed=[]
 for side,weaponname in [('r','SM_KnightSword'),('l','SM_KnightShield')]:
  weapon=next(a for a in actors if a.get_actor_label()==state+' - '+weaponname)
  # Scene/actor coordinates include mannequin yaw and row offset; convert to skeleton space.
  actor_tf=figure.get_actor_transform();w=weapon.get_actor_transform();C=tuple(actor_tf.inverse_transform_location(w.translation).to_tuple())
  worldaxis=unreal.MathLibrary.quat_rotate_vector(w.rotation,unreal.Vector(0,0,1));A=r.unit(tuple(unreal.MathLibrary.quat_unrotate_vector(actor_tf.rotation,worldaxis).to_tuple()));radius=1.7 if side=='r' else 2.
  for finger in ['index','middle','ring','pinky','thumb']:
   bones=[f'{finger}_{i:02d}_{side}' for i in [1,2,3]];c=r.components(pose);base=c[bones[0]]['p'];height=max(-5.,min(5.,r.dot(r.sub(base,C),A)));axispoint=r.add(C,r.mul(A,height));radial=r.unit(r.sub(base,axispoint))
   target=r.sub(axispoint,r.mul(radial,radius));budgets=[math.radians(x) for x in ([50,75,55] if finger=='thumb' else [85,105,80])]
   for iteration in range(18):
    for j in [2,1,0]:
     c=r.components(pose);joint=c[bones[j]]['p'];tip=r.add(c[bones[2]]['p'],r.mul(r.unit(r.sub(c[bones[2]]['p'],c[bones[1]]['p'])),1.8))
     v=r.unit(r.sub(tip,joint));u=r.unit(r.sub(target,joint));angle=min(math.acos(max(-1.,min(1.,r.dot(v,u)))),math.radians(9),budgets[j]);axis=r.cross(v,u)
     if angle<.0001 or r.length(axis)<.0001:continue
     r.turn(pose,bones[j],r.axisq(axis,angle));budgets[j]-=angle
   changed.extend(bones)
 count=unreal.AnimationLibrary.get_num_frames(clip);ctl=clip.get_editor_property('controller');ctl.open_bracket('Close knight hands around weapon grips',False)
 try:
  for bone in changed:
   transforms=[unreal.AnimPoseExtensions.get_bone_pose(unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.get_play_length()*i/count,unreal.AnimPoseEvaluationOptions()),bone,unreal.AnimPoseSpaces.LOCAL) for i in range(count+1)]
   assert ctl.set_bone_track_keys(bone,[t.translation for t in transforms],[unreal.Quat(*pose[bone]['q'])]*(count+1),[t.scale3d for t in transforms],False)
 finally:ctl.close_bracket(False)
 unreal.EditorAssetLibrary.save_loaded_asset(clip,False);report.append(dict(state=state,changedFingerTracks=changed))
(root/'unreal/AnimationWork/Knight/hand-close-20261103.json').write_text(json.dumps(report,indent=2));unreal.SystemLibrary.quit_editor()
