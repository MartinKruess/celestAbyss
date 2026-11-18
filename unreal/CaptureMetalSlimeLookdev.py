"""Capture and inspect the two metal drafts without changing the saved board."""
import json,time
from pathlib import Path
import unreal as u
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'output/slime-metal-lookdev';OUT.mkdir(parents=True,exist_ok=True)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert not editor.get_game_world()
views=[('01-neutral',(-85,-25,92),(-85,150,29)),
       ('02-combat',(-255,-25,110),(-255,150,40)),
       ('03-combat-side',(-410,60,125),(-255,150,40)),
       ('04-neutral-motion',(-85,-25,92),(-85,150,29)),
       ('05-metal-pair',(-170,-125,150),(-170,150,32))]
state={'index':0,'at':time.monotonic(),'shot':False,'busy':False}
def focus():
    name,xyz,aim=views[state['index']]
    eye=u.Vector(*xyz)
    editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(*aim)))
    levels.editor_set_game_view(True)
def tick(delta):
    if state['busy']:return
    state['busy']=True
    try:
        elapsed=time.monotonic()-state['at']
        path=OUT/(views[state['index']][0]+'.png')
        if not state['shot'] and elapsed>5:
            state.update(shot=True,at=time.monotonic())
            u.AutomationLibrary.take_high_res_screenshot(1400,1000,str(path))
        elif state['shot'] and path.exists() and elapsed>1:
            state['index']+=1
            if state['index']==len(views):
                u.unregister_slate_post_tick_callback(u._metal_capture_tick)
                (OUT/'captures.json').write_text(json.dumps([str(OUT/(v[0]+'.png')) for v in views],indent=2),encoding='utf-8')
                eye=u.Vector(-170,-125,150)
                editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(-170,150,32)))
                u.log('METAL_SLIME_CAPTURES_READY')
                return
            state.update(shot=False,at=time.monotonic());focus()
        elif state['shot'] and elapsed>20:
            u.unregister_slate_post_tick_callback(u._metal_capture_tick)
            u.log_error('METAL_CAPTURE_MISSING '+str(path))
    finally:state['busy']=False
focus()
u._metal_capture_tick=u.register_slate_post_tick_callback(tick)
