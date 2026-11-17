"""Loop the four crossbow state families with the selected Rifle Run for review."""
import unreal,time,json
from pathlib import Path
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if editor.get_game_world():raise RuntimeError('Stop gameplay before review')
for key in ['_crossbow_rifle_tick','_crossbow_states_tick']:
    if hasattr(unreal,key):
        unreal.unregister_slate_post_tick_callback(getattr(unreal,key));delattr(unreal,key)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Combat/Previews/L_CrossbowStatesReview')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
report=json.loads(Path('D:/Projects/celestAbyss/tmp/crossbow-states-review.json').read_text())
all_actors=actors.get_all_level_actors();items=[]
for a in all_actors:
    if a.get_actor_label()=='Review floor':a.set_actor_location(unreal.Vector(0,525,-2),False,False)
for row in report['rows']:
    actor=next(a for a in all_actors if a.get_actor_label()=='Crossbow - '+row['clip'])
    clip=unreal.load_asset(row['asset'])
    pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,0,unreal.AnimPoseEvaluationOptions())
    base=unreal.AnimPoseExtensions.get_bone_pose(pose,'pelvis',unreal.AnimPoseSpaces.WORLD).translation
    items.append((actor,clip,actor.get_actor_location(),base))
start=time.monotonic()
def tick(dt):
    elapsed=time.monotonic()-start
    for actor,clip,location,base in items:
        seconds=elapsed%clip.get_play_length()
        if 'Fire' in actor.get_actor_label():seconds=min((elapsed%2.5)*.5,clip.get_play_length())
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,seconds,unreal.AnimPoseEvaluationOptions())
        delta=unreal.AnimPoseExtensions.get_bone_pose(pose,'pelvis',unreal.AnimPoseSpaces.WORLD).translation-base
        actor.set_actor_location(location-unreal.Vector(delta.x,delta.y,0),False,False)
        unreal.CelestBreathingEditorLibrary.preview_animation_pose(actor.skeletal_mesh_component,clip,seconds)
unreal._crossbow_states_tick=unreal.register_slate_post_tick_callback(tick)
eye=unreal.Vector(1050,430,530);center=unreal.Vector(0,525,100)
editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,center))
actors.clear_actor_selection_set()
for cmd in ['r.EyeAdaptationQuality 0','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0','ShowFlag.Billboard 0','r.MotionBlurQuality 0','r.AntiAliasingMethod 0']:
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),cmd)
unreal.log('CROSSBOW_STATES_PREVIEW_RUNNING: City | Drawn idle | Rifle run | Soft fire')
