"""Capture reference movement timing and three spatial views; leave one loop."""
import time
from pathlib import Path
import unreal
state=unreal._celest_buff_gallery
state.update({'style':'Movement','freeze':.58,'view':0})
shots=[(.58,0,'main'),(.95,0,'late'),(.95,1,'side'),(.95,2,'top'),(1.10,0,'head-fade')]
stage={'index':0,'shot':False,'time':time.monotonic()}
def tick(delta):
    elapsed=time.monotonic()-stage['time']
    age,view,label=shots[stage['index']]
    if elapsed>2. and not stage['shot']:
        unreal.AutomationLibrary.take_high_res_screenshot(1600,1000,
            str(Path('D:/Projects/celestAbyss/tmp')/('movement-reference-'+label+'.png')))
        stage.update({'shot':True,'time':time.monotonic()})
    elif elapsed>3. and stage['shot']:
        if stage['index']+1<len(shots):
            stage.update({'index':stage['index']+1,'shot':False,'time':time.monotonic()})
            age,view,label=shots[stage['index']]
            state.update({'freeze':age,'view':view})
        else:
            state.update({'freeze':None,'view':0,'time':0.,'speed':1.})
            unreal.unregister_slate_post_tick_callback(unreal._celest_movement_review)
            unreal.log('[CelestMovementBuff] Five review views captured; movement-only loop at real speed restored.')
unreal._celest_movement_review=unreal.register_slate_post_tick_callback(tick)
