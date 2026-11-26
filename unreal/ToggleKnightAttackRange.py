"""Toggle the knight's 65 cm forward range marker in a running editor play session."""
import unreal


def toggle():
    previous = getattr(unreal, "_celest_knight_range_callback", None)
    if previous is not None:
        unreal.unregister_slate_post_tick_callback(previous)
        unreal._celest_knight_range_callback = None
        return

    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor.get_game_world()
    if not world:
        raise RuntimeError("Start a play session before enabling the range marker.")

    # KnightSword reach in CelestButcherAutoAttackContact.cpp, in Unreal centimetres.
    reach = 65.0
    green = unreal.LinearColor(0.15, 1, 0.05, 1)
    up = unreal.Vector(0, 0, 5)
    reported = False

    def draw(delta):
        nonlocal reported
        if editor.get_game_world() != world:
            unreal.unregister_slate_post_tick_callback(unreal._celest_knight_range_callback)
            unreal._celest_knight_range_callback = None
            return
        pc = unreal.GameplayStatics.get_player_controller(world, 0)
        pawn = unreal.GameplayStatics.get_player_pawn(world, 0) if pc else None
        if not pawn or not pc.player_state or pc.player_state.character.class_key.lower() != "knight":
            return
        start = pawn.get_actor_location()
        end = start + pawn.get_actor_forward_vector() * reach
        unreal.SystemLibrary.draw_debug_line(world, start, end, green, 0.0, 2.5)
        unreal.SystemLibrary.draw_debug_line(world, end - up, end + up, green, 0.0, 3.0)
        if not reported:
            unreal.log("Knight auto-attack range marker drawn (65 cm).")
            reported = True

    unreal._celest_knight_range_callback = unreal.register_slate_post_tick_callback(draw)


toggle()
