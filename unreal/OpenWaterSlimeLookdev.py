"""Open the saved comparison board and focus the blue water draft."""
import runpy,time
from pathlib import Path
import unreal as u
runpy.run_path(str(Path(__file__).with_name('OpenSlimeLookdev.py')))
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
body=next(a for a in actors if a.get_actor_label()=='Slime Lookdev Main Beeren - Farbreferenz')
position=body.get_actor_location()
eye=position+u.Vector(0,-165,100)
u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
    eye,u.MathLibrary.find_look_at_rotation(eye,position+u.Vector(0,0,37)))
u.log('WATER_SLIME_REVIEW_OPEN')
if '-CaptureWaterSlime' in u.SystemLibrary.get_command_line():
    path=Path(__file__).resolve().parents[1]/'output/slime-water-lookdev/01-water.png'
    state={'at':time.monotonic(),'requested':None,'busy':False}
    def tick(delta):
        if state['busy']:return
        state['busy']=True
        try:
            if state['requested'] is None and time.monotonic()-state['at']>5:
                state['requested']=time.time()
                u.AutomationLibrary.take_high_res_screenshot(1400,1000,str(path))
            elif state['requested'] and path.exists() and path.stat().st_mtime>=state['requested']:
                u.unregister_slate_post_tick_callback(u._water_review_capture)
                u.log('WATER_SLIME_REVIEW_CAPTURED')
        finally:state['busy']=False
    u._water_review_capture=u.register_slate_post_tick_callback(tick)
