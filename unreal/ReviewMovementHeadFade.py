"""Refresh the movement review and inspect only its final headward taper."""
from pathlib import Path
import runpy
import time
import unreal
runpy.run_path(str(Path(__file__).with_name('StartMovementBuffReview.py')),run_name='__movement_late_review__')
state=unreal._celest_buff_gallery
state.update({'freeze':1.10,'view':0})
started=time.monotonic()
done=False
def tick(delta):
    global done
    age=time.monotonic()-started
    if age>2 and not done:
        unreal.AutomationLibrary.take_high_res_screenshot(1600,1000,'D:/Projects/celestAbyss/tmp/movement-reference-head-fade.png')
        done=True
    if age>5:
        state.update({'freeze':None,'time':0.})
        unreal.unregister_slate_post_tick_callback(unreal._celest_movement_head_review)
        unreal.log('[CelestMovementBuff] Late headward taper captured; real-time movement loop restored.')
unreal._celest_movement_head_review=unreal.register_slate_post_tick_callback(tick)
