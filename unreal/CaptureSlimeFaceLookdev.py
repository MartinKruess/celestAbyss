"""Fixed-camera facial expression comparisons; leave no game running."""
from pathlib import Path
import json,time
import unreal as u
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'output/slime-face-lookdev'
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
views=[]
for row,family in enumerate(['blue','poison','metal','water']):
    y=-340-row*500
    views.append((family,(0,y-350,145),(0,y,35)))
views.append(('age-and-wild',(0,-2810,140),(0,-2450,30)))
state={'index':0,'at':time.monotonic(),'requested':None,'busy':False}
def focus():
    _,xyz,aim=views[state['index']]
    eye=u.Vector(*xyz)
    editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(*aim)))
    levels.editor_set_game_view(True)
def tick(delta):
    if state['busy']:return
    state['busy']=True
    try:
        path=OUT/('face-'+views[state['index']][0]+'.png')
        if state['requested'] is None and time.monotonic()-state['at']>5:
            state['requested']=time.time();u.AutomationLibrary.take_high_res_screenshot(1600,900,str(path))
        elif state['requested'] and path.exists() and path.stat().st_mtime>=state['requested']:
            state['index']+=1
            if state['index']==len(views):
                u.unregister_slate_post_tick_callback(u._face_views_tick)
                (OUT/'captures.json').write_text(json.dumps([str(OUT/('face-'+v[0]+'.png')) for v in views],indent=2),encoding='utf-8')
                u.log('SLIME_FACE_CAPTURES_READY');u.SystemLibrary.quit_editor();return
            state.update(at=time.monotonic(),requested=None);focus()
    finally:state['busy']=False
focus();u._face_views_tick=u.register_slate_post_tick_callback(tick)
