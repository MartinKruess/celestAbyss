"""Capture the held self-buff pose in three views, then leave a slow review loop."""
import time
from pathlib import Path
import unreal

state = unreal._celest_self_buff
state['freeze'] = .40
state['view'] = 0
stage = {'index':0,'time':time.monotonic(),'shot':False}
def review(delta):
    elapsed = time.monotonic()-stage['time']
    index = stage['index']
    state['view'] = index
    if elapsed > 2. and not stage['shot']:
        unreal.AutomationLibrary.take_high_res_screenshot(1280,720,
            str(Path('D:/Projects/celestAbyss/tmp')/('self-buff-'+('front','side','top')[index]+'.png')))
        stage['shot'] = True
        stage['time'] = time.monotonic()
    elif elapsed > 4. and stage['shot']:
        if index < 2:
            stage.update({'index':index+1,'time':time.monotonic(),'shot':False})
        else:
            state.update({'freeze':None,'view':0,'speed':.35})
            unreal.unregister_slate_post_tick_callback(unreal._celest_self_buff_review)
            unreal.log('[CelestSelfBuff] Three review views captured; loop left at 35 percent speed.')
unreal._celest_self_buff_review = unreal.register_slate_post_tick_callback(review)
