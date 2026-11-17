"""Open the summon portal and capture front and direct side views."""
from pathlib import Path
import time
import unreal as u

u.EditorPythonScripting.set_keep_python_script_alive(True)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert editor.get_editor_world().get_name() == 'L_SummonPortalReview'
u.get_editor_subsystem(u.LevelEditorSubsystem).editor_set_game_view(True)
u.SystemLibrary.execute_console_command(editor.get_editor_world(), 'r.EyeAdaptationQuality 0')
u.SystemLibrary.execute_console_command(editor.get_editor_world(), 'r.BloomQuality 1')
output = Path('D:/Projects/celestAbyss/output/summon-portal')
views = [
    ('portal-volumen-vorn', u.Vector(12, -365, 150)),
    ('portal-volumen-seite', u.Vector(365, 0, 150)),
    ('portal-volumen-schraeg', u.Vector(265, -295, 155)),
]
center = u.Vector(0, 0, 130)
started = time.monotonic()
view = 0
shot = False

def focus(index):
    eye = views[index][1]
    editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, center))

def capture(delta):
    global started, view, shot
    delay = time.monotonic() - started
    if not shot and delay > 3:
        shot = True
        started = time.monotonic()
        focus(view)
        u.AutomationLibrary.take_high_res_screenshot(1440, 1000, str(output / (views[view][0] + '.png')))
        u.log('SUMMON_PORTAL_CAPTURE ' + views[view][0])
    elif shot and delay > 2:
        if view == len(views) - 1:
            u.unregister_slate_post_tick_callback(u._summon_portal_capture)
            return
        view += 1
        focus(view)
        shot = False
        started = time.monotonic()

focus(0)
u._summon_portal_capture = u.register_slate_post_tick_callback(capture)
