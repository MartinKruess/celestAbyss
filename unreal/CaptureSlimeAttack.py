"""Read back the revised attack in front/side/top views and capture its phases."""
from pathlib import Path
import time
import unreal as u

u.EditorPythonScripting.set_keep_python_script_alive(True)
root=Path(__file__).resolve().parents[1]
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world()
assert levels.load_level('/Game/Creatures/Slimes/Prototype/L_SlimeReview')
levels.editor_set_game_view(True)
world=editor.get_editor_world()
for command in ['r.EyeAdaptationQuality 0','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0']:
    u.SystemLibrary.execute_console_command(world,command)
seq=u.load_asset('/Game/Creatures/Slimes/Prototype/LS_SlimeReview')
se=u.LevelSequenceEditorBlueprintLibrary
assert se.open_level_sequence(seq)
se.pause()
output=root/'output/slime-attack';output.mkdir(parents=True,exist_ok=True)
views=[('01-gather',219,(120,-370,150)),('02-forward-leap',238,(120,-370,170)),
       ('03-front-dent',258,(120,-370,150)),('04-rebound',283,(120,-370,170)),
       ('05-home',318,(120,-370,150)),('06-dent-front',258,(370,-110,120)),
       ('07-dent-top',258,(140,0,390))]
state={'i':0,'at':time.monotonic(),'shot':False}


def focus():
    name,frame,xyz=views[state['i']]
    se.set_current_time(frame);se.force_update()
    eye=u.Vector(*xyz)
    editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(55,0,65)))


def tick(delta):
    now=time.monotonic()
    if not state['shot'] and now-state['at']>4:
        state.update(shot=True,at=now)
        u.AutomationLibrary.take_high_res_screenshot(1440,1000,str(output/(views[state['i']][0]+'.png')))
    elif state['shot'] and now-state['at']>2:
        if state['i']==len(views)-1:
            u.unregister_slate_post_tick_callback(u._slime_attack_capture)
            u.SystemLibrary.quit_editor();return
        state.update(i=state['i']+1,at=now,shot=False);focus()


focus()
u._slime_attack_capture=u.register_slate_post_tick_callback(tick)
