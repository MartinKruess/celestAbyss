"""Capture the timed summoning preview and leave it looping in simulation."""
from pathlib import Path
import time
import unreal as u

u.EditorPythonScripting.set_keep_python_script_alive(True)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
world = editor.get_editor_world()
recall = world.get_name() == 'L_RecallPortalReview'
variant = 'Recall' if recall else 'Summon'
assert world.get_name() == f'L_{variant}PortalReview'
levels.editor_set_game_view(True)
u.SystemLibrary.execute_console_command(world, 'r.EyeAdaptationQuality 0')
u.SystemLibrary.execute_console_command(world, 'r.BloomQuality 1')
sequence = u.load_asset(f'/Game/Combat/VFX/SummonPortal/LS_{variant}PortalReview')
sequencer = u.LevelSequenceEditorBlueprintLibrary
assert sequencer.open_level_sequence(sequence)

output = Path('D:/Projects/celestAbyss/output/summon-portal')
frames = [('beschwoeren-sanft-01-aufflackern',8),('beschwoeren-sanft-02-durchscheinend',21),
          ('beschwoeren-sanft-03-offen',60)]
eye, center = u.Vector(275,-340,160), u.Vector(0,-35,116)
if recall:
    frames = [('zurueckrufen-01-strahl',38),('zurueckrufen-02-aufstieg',72),
              ('zurueckrufen-03-verschwunden',98)]
    eye, center = u.Vector(360,-430,355), u.Vector(0,0,135)
view = u.MathLibrary.find_look_at_rotation(eye, center)
index = 0
shot = False
staged = False
started = time.monotonic()

def stage():
    sequencer.set_current_time(frames[index][1])
    sequencer.force_update()
    editor.set_level_viewport_camera_info(eye, view)

def tick(delta):
    global index, shot, staged, started
    delay = time.monotonic() - started
    if not staged and delay > 2.5:
        staged = True
        started = time.monotonic()
        sequencer.pause()
        stage()
    elif not shot and staged and delay > .70:
        shot = True
        started = time.monotonic()
        name, frame = frames[index]
        editor.set_level_viewport_camera_info(eye, view)
        u.AutomationLibrary.take_high_res_screenshot(1440, 1000, str(output / (name + '.png')))
        u.log(f'SUMMON_PORTAL_TIMELINE_CAPTURE {name} frame={frame}')
    elif shot and delay > 2.:
        if index == len(frames)-1:
            u.unregister_slate_post_tick_callback(u._summon_portal_playback)
            sequencer.close_level_sequence()
            editor.set_level_viewport_camera_info(eye, view)
            u.EditorLevelLibrary.editor_play_simulate()
            return
        index += 1
        started = time.monotonic()
        shot = False
        staged = False

editor.set_level_viewport_camera_info(eye, view)
u._summon_portal_playback = u.register_slate_post_tick_callback(tick)
