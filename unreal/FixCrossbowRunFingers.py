"""Repair only state 03 finger/metacarpal tracks from the existing Quinn Rifle grip."""
import unreal,json
from pathlib import Path
clip=unreal.load_asset('/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Rifle_Run')
reference=unreal.load_asset('/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Idle_Drawn')
pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(reference,0,unreal.AnimPoseEvaluationOptions())
names=[n for n in unreal.AnimPoseExtensions.get_bone_names(pose) if str(n).startswith(('thumb_','index_','middle_','ring_','pinky_'))]
frames=unreal.AnimationLibrary.get_num_frames(clip)
all_names=unreal.AnimPoseExtensions.get_bone_names(pose)
other_names=[n for n in all_names if n not in names]
def sample_others():
    result=[]
    for i in range(frames+1):
        p=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,i/60.,unreal.AnimPoseEvaluationOptions())
        result.append([str(unreal.AnimPoseExtensions.get_bone_pose(p,n,unreal.AnimPoseSpaces.LOCAL)) for n in other_names])
    return result
before=sample_others()
ctl=clip.get_editor_property('controller');ctl.open_bracket('Repair crossbow state 03 finger anatomy',False)
try:
    tracks={str(n).lower() for n in clip.get_editor_property('data_model_interface').get_bone_track_names()}
    for n in names:
        if str(n).lower() not in tracks:ctl.add_bone_curve(n,False)
        t=unreal.AnimPoseExtensions.get_bone_pose(pose,n,unreal.AnimPoseSpaces.LOCAL)
        assert ctl.set_bone_track_keys(n,[t.translation]*(frames+1),[t.rotation]*(frames+1),[t.scale3d]*(frames+1),False)
finally:ctl.close_bracket(False)
assert sample_others()==before,'Non-finger tracks changed'
unreal.EditorAssetLibrary.set_metadata_tag(clip,'Celest.GripCorrection','State 03 only: Finger and metacarpal local transforms from corrected state 02; source preserved')
unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
Path('D:/Projects/celestAbyss/tmp/crossbow-run-finger-repair.json').write_text(json.dumps(dict(asset=clip.get_path_name(),bones=[str(n) for n in names],frames=frames,state06Modified=False),indent=2))


actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for key in ['_crossbow_states_tick','_crossbow_grip_review_tick']:
    if hasattr(unreal,key):unreal.unregister_slate_post_tick_callback(getattr(unreal,key));delattr(unreal,key)
for actor in actors.get_all_level_actors():
    label=actor.get_actor_label()
    if '04 Run - Forward' in label or '05 Run - Alternative' in label:actors.destroy_actor(actor)
    elif '06 Fire - reduced recoil' in label:
        actor.set_actor_label(label.replace('06 Fire - reduced recoil','04 Fire - reduced recoil'))
        if isinstance(actor,unreal.SkeletalMeshActor):actor.set_actor_location(unreal.Vector(0,630,0),False,False)
report_path=Path('D:/Projects/celestAbyss/tmp/crossbow-states-review.json')
report=json.loads(report_path.read_text());report['rows']=[row for row in report['rows'] if 'Run - Forward' not in row['clip'] and 'Run - Alternative' not in row['clip']]
for row in report['rows']:
    for key in ['clip','actor']:row[key]=row[key].replace('06 Fire - reduced recoil','04 Fire - reduced recoil')
report['status']='Four selected states; state 03 fingers corrected; state 04 aim unchanged'
report_path.write_text(json.dumps(report,indent=2))
a=next(a for a in actors.get_all_level_actors() if a.get_actor_label()=='Crossbow - 03 Run - Rifle')
unreal.CelestBreathingEditorLibrary.preview_animation_pose(a.skeletal_mesh_component,clip,.1)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
unreal.log('CROSSBOW_FOUR_STATES_AND_RUN_GRIP_READY; non-finger poses unchanged over all 41 frames')
