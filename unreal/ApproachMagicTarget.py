import unreal,time

def approach():
    world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn=unreal.GameplayStatics.get_player_character(world,0)
    goal=unreal.Vector(300,950,0)
    started=time.monotonic();control={'handle':None}
    def tick(delta):
        try:
            pos=pawn.get_actor_location();offset=goal-pos
            distance=(offset.x**2+offset.y**2)**.5
            if distance<=395 or time.monotonic()-started>3:
                unreal.unregister_slate_post_tick_callback(control['handle']);unreal.log('[CelestMagicCheck] Approach stopped; callback removed.');return
            pawn.add_movement_input(unreal.Vector(offset.x/distance,offset.y/distance,0),1,False)
        except Exception:
            unreal.unregister_slate_post_tick_callback(control['handle']);raise
    control['handle']=unreal.register_slate_post_tick_callback(tick)
approach()
