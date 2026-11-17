"""Opt-in local smoke test: normal login and character entry with a fresh PIE session per character."""
import json
import os
import time
from pathlib import Path
import unreal

root = Path(__file__).resolve().parent

characters = json.loads(Path(os.environ['CELEST_ENTRY_CHARACTERS']).read_text(encoding='utf-8-sig'))
report = Path(os.environ['CELEST_ENTRY_REPORT'])
results = []
report.write_text('[]', encoding='utf-8')
state = {'phase': 'login', 'index': 0, 'deadline': time.monotonic() + 90}

def persist():
    report.write_text(json.dumps(results, ensure_ascii=False, indent=2), encoding='utf-8')

def finish(error=None):
    if error:
        results.append({'name': characters[state['index']]['name'], 'success': False, 'error': error})
        unreal.log_error('[CelestEntrySmoke] ' + error)
    persist()
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_end_play()
    state.update(phase='quit', deadline=time.monotonic() + 3)

def tick(delta):
    now = time.monotonic()
    if state['phase'] == 'quit':
        if now >= state['deadline']:
            unreal.unregister_slate_post_tick_callback(unreal._celest_entry_smoke_tick)
            unreal.SystemLibrary.quit_editor()
        return
    if now > state['deadline']:
        finish('Normal character entry or save timed out')
        return
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if state['phase'] == 'closing' and world is None and now >= state['restart_at']:
        state['index'] += 1
        if state['index'] >= len(characters):
            finish()
            return
        state.update(phase='login', deadline=now + 60)
        unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_begin_play()
        return
    if world is None:
        return
    pc = unreal.GameplayStatics.get_player_controller(world, 0)
    flow = unreal.CelestFrontendFlowSubsystem.get_frontend_flow(world)
    if pc is None or flow is None:
        return
    phase = state['phase']
    if phase == 'login':
        if os.environ.get('CELEST_ENTRY_IMPAIRED') == '1':
            for command in ('NetEmulation.PktLoss 15', 'NetEmulation.PktIncomingLoss 15', 'NetEmulation.PktLag 80'):
                unreal.SystemLibrary.execute_console_command(world, command)
        account = json.loads(Path(os.environ['CELEST_DEV_ACCOUNT_FILE']).read_text(encoding='utf-8-sig'))
        action = unreal.get_default_object(unreal.CelestFrontendApiAsyncAction).call_method('Login', args=(world, account['username'], account['password']))
        account.clear()
        unreal._celest_entry_smoke_login = action
        state.update(phase='roster', deadline=now + 60)
        action.call_method('Activate')
        return
    if phase in ('roster', 'saving') and flow.get_step() == unreal.CelestFrontendStep.CHARACTERS and not flow.is_busy():
        if phase == 'saving':
            state['index'] += 1
        if state['index'] >= len(characters):
            finish()
            return
        wanted = characters[state['index']]
        chosen = next((c for c in flow.get_characters() if c.character_name == wanted['name']), None)
        if chosen is None:
            finish('Requested existing character missing; roster=' + json.dumps([(c.character_name, c.class_key) for c in flow.get_characters()], ensure_ascii=True))
            return
        if 'expectedAdvanced' in wanted and chosen.advanced_class != wanted['expectedAdvanced']:
            finish('Character selection has incorrect advancement state')
            return
        flow.select_character(chosen.character_id)
        flow.enter_selected_character()
        state.update(phase='connecting', deadline=now + 60)
    elif phase == 'connecting' and flow.get_step() == unreal.CelestFrontendStep.PLAYING:
        wanted = characters[state['index']]
        player_state = pc.get_editor_property('player_state')
        hud = next((widget for widget in unreal.ObjectIterator(unreal.CelestCharacterWidget) if widget.call_method('IsInViewport') and widget.call_method('GetOwningPlayer') == pc), None)
        if pc.call_method('K2_GetPawn') is None or player_state is None or hud is None or not hud.call_method('IsInViewport'):
            return
        skills = player_state.get_editor_property('skills')
        expected_count = player_state.get_editor_property('skill_catalog_count')
        if len(skills) != expected_count:
            return
        character = player_state.get_editor_property('character')
        numbers = {skill.number for skill in skills}
        if 'expectedAdvanced' in wanted and character.advanced_class != wanted['expectedAdvanced']:
            finish('Dedicated character has incorrect advancement state')
            return
        if any(number not in numbers for number in wanted.get('visibleSkillNumbers', [])) or any(number in numbers for number in wanted.get('hiddenSkillNumbers', [])):
            finish('Dedicated skill discovery does not match reached level and quest state')
            return
        results.append(dict(wanted, success=True,
                            readiness='Playing: pawn, vitals, stats, complete skill catalogue and HUD received',
                            hudInViewport=True, skillCount=len(skills), advancedClass=character.advanced_class,
                            networkProfile='15% incoming/outgoing loss, 80ms outgoing lag' if os.environ.get('CELEST_ENTRY_IMPAIRED') == '1' else 'normal'))
        persist()
        unreal.log('[CelestEntrySmoke] Ready: ' + wanted['name'] + ' / ' + wanted['classKey'])
        state.update(phase='hold', hold_until=now + 2, deadline=now + 60)
    elif phase == 'hold' and now >= state['hold_until']:
        unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_end_play()
        state.update(phase='closing', restart_at=now + 3, deadline=now + 60)

def guarded_tick(delta):
    try:
        tick(delta)
    except Exception as error:
        finish(str(error))

unreal._celest_entry_smoke_tick = unreal.register_slate_post_tick_callback(guarded_tick)

if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world() is None:
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_begin_play()
