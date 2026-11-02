import unreal,time
try:unreal.unregister_slate_post_tick_callback(unreal._four_rolls_tick)
except Exception:pass
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for actor in actors.get_all_level_actors():
 if isinstance(actor,unreal.SkeletalMeshActor) and actor.get_actor_label()!='4 - Stand_To_Roll':actors.destroy_actor(actor)
 if isinstance(actor,unreal.TextRenderActor):actors.destroy_actor(actor)
actor=next(a for a in actors.get_all_level_actors() if a.get_actor_label()=='4 - Stand_To_Roll')
mesh=actor.skeletal_mesh_component
clip=unreal.load_asset('/Game/Combat/Animations/Candidates/Mixamo20261029/A_Mixamo_Stand_To_Roll')
actor.set_actor_location(unreal.Vector(0,0,0),False,False)
def tick(dt,mesh=mesh,clip=clip,started=time.monotonic(),clock=time.monotonic,u=unreal):
 t=(clock()-started)%(clip.get_play_length()+.7)
 u.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,min(t,clip.get_play_length()-.001))
unreal._four_rolls_tick=unreal.register_slate_post_tick_callback(tick)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
center=unreal.Vector(0,0,85);eye=unreal.Vector(500,400,240)
editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,center))
unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),'DisableAllScreenMessages')
unreal.log('STAND_TO_ROLL_SOLO_READY')
