"""Editor-only opt-in test entry. Uses normal login, roster, ticket and admission APIs."""
import json
import os
import time
from pathlib import Path
import unreal

mode = os.environ.get('CELEST_DEV_ENTRY_MODE', 'Login')
account_file = os.environ.get('CELEST_DEV_ACCOUNT_FILE', '')
character_name = os.environ.get('CELEST_DEV_CHARACTER', '')
deadline = time.monotonic() + 60
phase = 'world'

def stop(message, error=False):
    unreal.unregister_slate_post_tick_callback(unreal._celest_dev_entry_tick)
    (unreal.log_error if error else unreal.log)('[CelestDev] ' + message)

def tick(delta):
    global phase
    if time.monotonic() > deadline:
        stop('Test entry timed out; use the visible menu to retry.', True)
        return
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if world is None or unreal.GameplayStatics.get_player_controller(world, 0) is None:
        return
    flow = unreal.CelestFrontendFlowSubsystem.get_frontend_flow(world)
    if flow is None:
        return
    if phase == 'world':
        if mode == 'Login':
            stop('Normal login screen ready.')
            return
        if flow.get_step() == unreal.CelestFrontendStep.PLAYING:
            stop('An active character is already in the world; use the game menu to return safely.', True)
            return
        if flow.get_step() == unreal.CelestFrontendStep.CHARACTERS:
            phase = 'roster'
            return
        try:
            account = json.loads(Path(account_file).read_text(encoding='utf-8-sig'))
            action = unreal.get_default_object(unreal.CelestFrontendApiAsyncAction).call_method(
                'Login', args=(world, account['username'], account['password']))
            account.clear()
        except Exception:
            stop('Local test account could not be read; credentials omitted.', True)
            return
        def failed(error):
            stop('Test login failed: ' + str(error.code), True)
        action.on_failure.add_callable(failed)
        unreal._celest_dev_login = action
        phase = 'roster'
        action.call_method('Activate')
    elif phase == 'roster' and flow.get_step() == unreal.CelestFrontendStep.CHARACTERS and not flow.is_busy():
        if mode == 'Selection':
            stop('Test login complete; character selection ready.')
            return
        characters = flow.get_characters()
        chosen = next((c for c in characters if c.character_name == character_name), None) if character_name else (characters[0] if characters else None)
        if chosen is None:
            stop('Requested test character is missing; no character was created.', True)
            return
        flow.select_character(chosen.character_id)
        phase = 'connecting'
        flow.enter_selected_character()
    elif phase == 'connecting' and flow.get_step() == unreal.CelestFrontendStep.PLAYING:
        stop('Dedicated Server admitted the test character; gameplay ready.')

unreal._celest_dev_entry_tick = unreal.register_slate_post_tick_callback(tick)
if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world() is None:
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_begin_play()
