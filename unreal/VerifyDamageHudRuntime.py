"""Bounded client movement and HUD check using normal movement prediction."""
import unreal
import time
import json
from pathlib import Path

def start_check():
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn = unreal.GameplayStatics.get_player_character(world, 0)
    state = pawn.get_editor_property('player_state')
    hud = unreal.find_object(None, '/Engine/Transient.UnrealEdEngine_0:GameInstance_0.WBP_CharacterHUD_C_0')
    label = unreal.find_object(hud, 'CelestRuntimeHUDTree.HPText')
    output = Path('D:/Projects/celestAbyss/tmp/damage-hud-runtime-check.json')
    started = time.monotonic()
    samples = []
    control = {'handle': None, 'last_sample': -1}
    def tick(delta):
        try:
            age = time.monotonic() - started
            location = pawn.get_actor_location()
            # Enter the plate, stay for several pulses, leave and recover.
            target = unreal.Vector(650, 650, location.z) if age < 12 else unreal.Vector(1100, 650, location.z)
            offset = target - location
            distance = (offset.x * offset.x + offset.y * offset.y) ** .5
            if distance > 18 and age < 18:
                pawn.add_movement_input(unreal.Vector(offset.x / distance, offset.y / distance, 0), 1.0, False)
            second = int(age)
            if second != control['last_sample']:
                control['last_sample'] = second
                hp = state.get_editor_property('health')
                mp = state.get_editor_property('mana')
                samples.append({'second': second, 'x': location.x, 'y': location.y, 'health': hp.current, 'mana': mp.current, 'hud': str(label.get_text())})
            if age >= 28:
                unreal.unregister_slate_post_tick_callback(control['handle'])
                output.write_text(json.dumps({'samples': samples}, indent=2))
                unreal.log('[HudCheck] Movement check complete; callback removed.')
        except Exception as error:
            unreal.unregister_slate_post_tick_callback(control['handle'])
            output.write_text(json.dumps({'error': str(error), 'samples': samples}, indent=2))
            unreal.log_error('[HudCheck] Check stopped: ' + str(error))
    control['handle'] = unreal.register_slate_post_tick_callback(tick)
    unreal.log('[HudCheck] Bounded movement check started.')

start_check()
