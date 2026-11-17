"""Restore clean local finger chains from the live Idle reference; preserve wrists, poses and docks."""
import unreal,json,shutil,time
from pathlib import Path
root=Path('D:/Projects/celestAbyss');editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert not editor.get_game_world(),'Stop PIE before hand authoring'
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
figures={state:next(a for a in actors if a.get_actor_label().endswith('Knight - '+state)) for state in ['Idle','Prepare','Ready','Fight']}
def animation(actor):return actor.skeletal_mesh_component.get_editor_property('animation_data').get_editor_property('anim_to_play')
source=animation(figures['Idle']);assert isinstance(source,unreal.AnimSequence)
opts=unreal.AnimPoseEvaluationOptions();opts.set_editor_property('should_retarget',False)
pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(source,0.,opts)
names=[str(b) for b in unreal.AnimPoseExtensions.get_bone_names(pose)]
fingers=[b for b in names if b.startswith(('index_','middle_','ring_','pinky_','thumb_')) and b.endswith(('_l','_r'))]
assert len(fingers)>=30
clean={b:unreal.AnimPoseExtensions.get_bone_pose(pose,b,unreal.AnimPoseSpaces.LOCAL) for b in fingers}
backup=root/'unreal/AnimationWork/Knight'/('BeforeOpenHandRestore-'+str(time.time_ns()));backup.mkdir(parents=True)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);assert levels.save_current_level()
world=editor.get_editor_world();level_path=world.get_path_name().split('.')[0]
level_file=Path(unreal.Paths.project_content_dir())/(level_path.replace('/Game/','')+'.umap')
if level_file.is_file():shutil.copy2(level_file,backup/level_file.name)
report={'source':source.get_path_name(),'copiedFingerBones':fingers,'states':[],'weaponDocks':{}}
for a in actors:
 if 'SM_Knight' in a.get_actor_label():
  c=a.get_editor_property('root_component');report['weaponDocks'][a.get_actor_label()]={'position':list(c.get_editor_property('relative_location').to_tuple()),'rotation':list(c.get_editor_property('relative_rotation').to_tuple())}
for state in ['Prepare','Ready','Fight']:
 actor=figures[state];clip=animation(actor);assert isinstance(clip,unreal.AnimSequence) and clip!=source
 path=clip.get_path_name().split('.')[0];file=Path(unreal.Paths.project_content_dir())/(path.replace('/Game/','')+'.uasset')
 shutil.copy2(file,backup/file.name)
 count=unreal.AnimationLibrary.get_num_frames(clip);controller=clip.get_editor_property('controller');tracks={str(b) for b in clip.get_editor_property('data_model_interface').get_bone_track_names()}
 controller.open_bracket('Restore clean Idle finger chains, both hands',False)
 try:
  for bone,t in clean.items():
   if bone not in tracks:controller.add_bone_curve(bone,False)
   assert controller.set_bone_track_keys(bone,[t.translation]*(count+1),[t.rotation]*(count+1),[t.scale3d]*(count+1),False),bone
 finally:controller.close_bracket(False)
 assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
 unreal.CelestBreathingEditorLibrary.preview_animation_pose(actor.skeletal_mesh_component,clip,0.)
 report['states'].append({'state':state,'asset':clip.get_path_name(),'frames':count})
assert levels.save_current_level()
(root/'unreal/AnimationWork/Knight/open-hand-restore-20261104.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
unreal.log('KNIGHT_OPEN_HANDS_RESTORED: Idle fingers copied to both hands of Prepare/Ready/Fight; body, wrists and equipment docks retained.')
