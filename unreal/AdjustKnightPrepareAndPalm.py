"""Keep Prepare sword stowed; dock Ready/Fight sword grips at the palm."""
import unreal, json, shutil, time
from pathlib import Path
root=Path('D:/Projects/celestAbyss')
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert not editor.get_game_world()
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
figures={s:next(a for a in actors if a.get_actor_label().endswith('Knight - '+s)) for s in ['Idle','Prepare','Ready','Fight']}
def clip(s):return figures[s].skeletal_mesh_component.get_editor_property('animation_data').get_editor_property('anim_to_play')
def sword(s):return next(a for a in actors if a.get_actor_label()==s+' - SM_KnightSword')
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.save_current_level()
backup=root/'unreal/AnimationWork/Knight'/('BeforePreparePalm-'+str(time.time_ns()));backup.mkdir(parents=True)
content=Path(unreal.Paths.project_content_dir())
level=editor.get_editor_world().get_path_name().split('.')[0]
for path,ext in [(level,'.umap'),(clip('Prepare').get_path_name().split('.')[0],'.uasset')]:
 f=content/(path.replace('/Game/','')+ext);shutil.copy2(f,backup/f.name)
opts=unreal.AnimPoseEvaluationOptions();opts.set_editor_property('should_retarget',False)
pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip('Idle'),0.,opts)
names=[str(b) for b in unreal.AnimPoseExtensions.get_bone_names(pose)]
arm=[b for b in names if b.endswith('_r') and (b.startswith(('upperarm','lowerarm')) or b=='hand_r')]
target=clip('Prepare');controller=target.get_editor_property('controller');count=unreal.AnimationLibrary.get_num_frames(target)
tracks={str(b) for b in target.get_editor_property('data_model_interface').get_bone_track_names()}
controller.open_bracket('Prepare: relaxed Idle right arm',False)
try:
 for bone in arm:
  t=unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.LOCAL)
  if bone not in tracks:controller.add_bone_curve(bone,False)
  assert controller.set_bone_track_keys(bone,[t.translation]*(count+1),[t.rotation]*(count+1),[t.scale3d]*(count+1),False)
finally:controller.close_bracket(False)
assert unreal.EditorAssetLibrary.save_loaded_asset(target,False)
unreal.CelestBreathingEditorLibrary.preview_animation_pose(figures['Prepare'].skeletal_mesh_component,target,0.)
# Copy the user's live Idle dock, including its exact socket and relative transform.
idle=sword('Idle').get_editor_property('root_component');prepare=sword('Prepare')
prepare.attach_to_component(figures['Prepare'].skeletal_mesh_component,idle.get_attach_socket_name(),unreal.AttachmentRule.KEEP_RELATIVE,unreal.AttachmentRule.KEEP_RELATIVE,unreal.AttachmentRule.KEEP_RELATIVE,False)
c=prepare.get_editor_property('root_component')
for prop in ['relative_location','relative_rotation','relative_scale3d']:c.set_editor_property(prop,idle.get_editor_property(prop))
report={'prepareArmBones':arm,'docks':{}}
for state in ['Ready','Fight']:
 mesh=figures[state].skeletal_mesh_component
 hand=mesh.get_socket_location('hand_r');index=mesh.get_socket_location('index_01_r');pinky=mesh.get_socket_location('pinky_01_r')
 knuckles=(index+pinky)*.5;forward=unreal.MathLibrary.normal(knuckles-hand);across=unreal.MathLibrary.normal(index-pinky)
 # Palm interior halfway between wrist and knuckles; the grip's modeled origin is its center.
 normal=unreal.MathLibrary.normal(unreal.MathLibrary.cross_vector_vector(across,forward))
 thumb=mesh.get_socket_location('thumb_03_r')
 if unreal.MathLibrary.dot_vector_vector(normal,thumb-knuckles)<0:normal=normal*-1
 pos=hand+(knuckles-hand)*.65+normal*2.0
 rot=unreal.MathLibrary.make_rot_from_zy(across,forward)
 w=sword(state);w.set_actor_location_and_rotation(pos,rot,False,False)
for state in figures:
 c=sword(state).get_editor_property('root_component')
 report['docks'][state]={'socket':str(c.get_attach_socket_name()),'position':list(c.get_editor_property('relative_location').to_tuple()),'rotation':list(c.get_editor_property('relative_rotation').to_tuple())}
assert levels.save_current_level()
(root/'unreal/AnimationWork/Knight/prepare-palm-20261104.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
eye=unreal.Vector(770,-315,330);editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,unreal.Vector(0,-315,95)))
unreal.log('KNIGHT_PREPARE_PALM_DONE')
