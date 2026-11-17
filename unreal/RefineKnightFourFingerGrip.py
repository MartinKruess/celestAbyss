"""Small anatomical finger closure/adduction; preserve thumbs and live weapon docks."""
import unreal, json, math, types, shutil, time
from pathlib import Path
root=Path('D:/Projects/celestAbyss')
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem);assert not editor.get_game_world()
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
figures={s:next(a for a in actors if a.get_actor_label()=='0'+str(i)+' Knight - '+s) for s,i in [('Ready',3),('Fight',4)]}
clips={s:a.skeletal_mesh_component.get_editor_property('animation_data').get_editor_property('anim_to_play') for s,a in figures.items()}
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);assert levels.save_current_level()
backup=root/'unreal/AnimationWork/Knight'/('BeforeFourFingerRefine-'+str(time.time_ns()));backup.mkdir(parents=True)
for s,c in clips.items():
 assert unreal.EditorAssetLibrary.save_loaded_asset(c,False)
 f=Path(unreal.Paths.project_content_dir())/(c.get_path_name().split('.')[0].replace('/Game/','')+'.uasset');shutil.copy2(f,backup/f.name)
level=editor.get_editor_world().get_path_name().split('.')[0]
shutil.copy2(Path(unreal.Paths.project_content_dir())/(level.replace('/Game/','')+'.umap'),backup/'L_KnightStatesGripReview.umap')
opts=unreal.AnimPoseEvaluationOptions();opts.set_editor_property('should_retarget',False)
samples={s:unreal.AnimPoseExtensions.get_anim_pose_at_time(c,0.,opts) for s,c in clips.items()}
space=unreal.AnimPoseSpaces.LOCAL
bones=[f'{f}_{i:02d}_r' for f in ['index','middle','ring','pinky'] for i in [1,2,3]]
rig=types.ModuleType('finger_math')
exec((root/'unreal/GestureRig.py').read_text().split('if unreal.get_editor_subsystem')[0],rig.__dict__)
exec('def components'+(root/'unreal/GestureRig.py').read_text().split('def components',1)[1].split('rest=components(base)',1)[0],rig.__dict__)
names=[str(n) for n in unreal.AnimPoseExtensions.get_bone_names(samples['Ready'])]
mesh=figures['Ready'].skeletal_mesh_component
rig.names=names;rig.parents={n:str(mesh.get_parent_bone(n)) for n in names}
pose={n:{'p':tuple(t.translation.to_tuple()),'q':tuple(t.rotation.to_tuple()),'s':tuple(t.scale3d.to_tuple())} for n in names for t in [unreal.AnimPoseExtensions.get_bone_pose(samples['Ready'],n,space)]}
comp=rig.components(pose)
across=rig.unit(rig.sub(comp['index_01_r']['p'],comp['pinky_01_r']['p']))
tips={f:comp[f+'_03_r']['p'] for f in ['index','middle','ring','pinky']}
center=sum(rig.dot(p,across) for p in tips.values())/4
for finger in tips:
 # Mild adduction at the knuckle, never translate/scale individual phalanges.
 bone=finger+'_01_r';joint=comp[bone]['p'];direction=rig.sub(tips[finger],joint)
 shift=(center-rig.dot(tips[finger],across))*.20
 delta=rig.between(direction,rig.add(direction,rig.mul(across,shift)))
 angle=2*math.acos(min(1.,abs(delta[3])))
 if angle>math.radians(3):delta=rig.slerp((0,0,0,1),delta,math.radians(3)/angle)
 rig.turn(pose,bone,delta)
 for i,deg in [(2,-4),(3,-3)]:
  b=f'{finger}_{i:02d}_r';pose[b]['q']=rig.qmul(pose[b]['q'],rig.axisq((0,0,1),math.radians(deg)))
report={'backup':str(backup),'changed':bones,'states':{},'weaponDocks':{}}
for a in actors:
 if 'SM_Knight' in a.get_actor_label():
  c=a.get_editor_property('root_component');report['weaponDocks'][a.get_actor_label()]={'socket':str(c.get_attach_socket_name()),'position':list(c.get_editor_property('relative_location').to_tuple()),'rotation':list(c.get_editor_property('relative_rotation').to_tuple())}
for state,clip in clips.items():
 ctl=clip.get_editor_property('controller');count=unreal.AnimationLibrary.get_num_frames(clip)
 curves={str(n) for n in unreal.AnimationLibrary.get_animation_curve_names(clip,unreal.RawCurveTrackTypes.RCT_TRANSFORM)}
 # Bake just these twelve evaluated finger rotations, avoiding additive double application.
 ctl.open_bracket('Refine four right fingers; retain thumb and equipment alignment',False)
 try:
  for bone in bones:
   t=unreal.AnimPoseExtensions.get_bone_pose(samples[state],bone,space)
   if bone in curves:unreal.AnimationLibrary.remove_curve(clip,bone,False)
   assert ctl.set_bone_track_keys(bone,[t.translation]*(count+1),[unreal.Quat(*pose[bone]['q'])]*(count+1),[t.scale3d]*(count+1),False)
 finally:ctl.close_bracket(False)
 assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
 unreal.CelestBreathingEditorLibrary.preview_animation_pose(figures[state].skeletal_mesh_component,clip,0.)
 after=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,0.,opts)
 errors={}
 for bone in ['thumb_01_r','thumb_02_r','thumb_03_r','hand_r']:
  a=unreal.AnimPoseExtensions.get_bone_pose(samples[state],bone,space);b=unreal.AnimPoseExtensions.get_bone_pose(after,bone,space)
  dot=abs(sum(x*y for x,y in zip(a.rotation.to_tuple(),b.rotation.to_tuple())))
  errors[bone]=math.degrees(2*math.acos(min(1.,dot)))
 assert max(errors.values())<.15,errors
 report['states'][state]={'asset':clip.get_path_name(),'preservedBoneRotationErrorDegrees':errors}
assert levels.save_current_level()
(root/'unreal/AnimationWork/Knight/four-finger-refine-20261104.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
unreal.log('KNIGHT_FOUR_FINGER_REFINE_DONE')
