"""Isolated UI layout review; never logs in or modifies a player."""
import time
import unreal
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert not editor.get_game_world()
assert level.new_level('/Game/Combat/Previews/L_DeathScreen_Review_'+str(time.time_ns()))
world=editor.get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode',unreal.GameModeBase)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
floor=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(0,0,-1))
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(unreal.Vector(12,12,1))
light=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,400))
light.set_actor_rotation(unreal.Rotator(pitch=-50,yaw=-30),False)
light.light_component.set_editor_property('intensity',4.)
camera=actors.spawn_actor_from_class(unreal.CameraActor,unreal.Vector(280,-220,220))
camera.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(camera.get_actor_location(),unreal.Vector(0,0,40)),False)
state={'phase':0,'at':time.monotonic()}
def tick(delta):
    elapsed=time.monotonic()-state['at']
    game=editor.get_game_world()
    if state['phase']==0 and game:
        pc=unreal.GameplayStatics.get_player_controller(game,0)
        if not pc:return
        cams=unreal.GameplayStatics.get_all_actors_of_class(game,unreal.CameraActor)
        pc.set_view_target_with_blend(cams[0])
        library=unreal.get_default_object(unreal.load_class(None,'/Script/UMG.WidgetBlueprintLibrary'))
        unreal._death_review_widget=library.call_method('Create',args=(game,unreal.CelestDeathScreen,pc))
        unreal._death_review_widget.add_to_viewport(100)
        state.update(phase=1,at=time.monotonic())
    elif state['phase']==1 and elapsed>3:
        unreal.SystemLibrary.execute_console_command(game,'Shot SHOWUI filename=D:/Projects/celestAbyss/tmp/death-screen-review.png')
        state.update(phase=2,at=time.monotonic())
    elif state['phase']==2 and elapsed>3:
        level.editor_request_end_play()
        state.update(phase=3,at=time.monotonic())
    elif state['phase']==3 and not game and elapsed>2:
        unreal.unregister_slate_post_tick_callback(unreal._death_screen_review_tick)
        level.save_current_level()
        unreal.log('[CelestDeath] Death screen layout captured.')
        unreal.SystemLibrary.quit_editor()
unreal._death_screen_review_tick=unreal.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
