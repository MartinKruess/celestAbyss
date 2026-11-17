"""Review chosen crossbow sources; Fire plays slowly, Equip shows its opening stance."""
import time,unreal
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if editor.get_game_world():raise RuntimeError('Stop gameplay before the crossbow comparison')
if hasattr(unreal,'_crossbow_rifle_tick'):
    unreal.unregister_slate_post_tick_callback(unreal._crossbow_rifle_tick)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Combat/Previews/L_CrossbowRifleReview')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
full=unreal.load_asset('/Game/Combat/Animations/Crossbow/ReferenceWork/A_RifleFire_FullPose_Review')
idle=unreal.load_asset('/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS')
fire_actor=next(a for a in actors.get_all_level_actors() if a.get_actor_label()=='Crossbow - MM_Rifle_Fire')
start=time.monotonic()
def tick(dt):
    phase=(time.monotonic()-start)%3.
    clip=full if phase<full.get_play_length()*2 else idle
    seconds=phase*.5 if clip==full else 0
    unreal.CelestBreathingEditorLibrary.preview_animation_pose(fire_actor.skeletal_mesh_component,clip,seconds)
unreal._crossbow_rifle_tick=unreal.register_slate_post_tick_callback(tick)
center=fire_actor.get_actor_location()+unreal.Vector(0,0,135)
eye=center+unreal.Vector(150,170,40)
editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,center))
actors.clear_actor_selection_set()
for cmd in ['r.EyeAdaptationQuality 0','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0']:
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),cmd)
unreal.log('CROSSBOW_CHOSEN_SOURCES: Idle ADS | Equip opening stance | Fire at half speed; rough grip only.')
