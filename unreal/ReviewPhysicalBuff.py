"""Capture the physical draft from three directions, then restore its loop."""
import time
from pathlib import Path
import unreal
state=unreal._celest_buff_gallery
shots=[(.24,0,'main'),(.24,1,'side'),(.24,2,'top'),(-.06,0,'left-step'),(.085,1,'right-step'),(.86,0,'effect'),(1.08,0,'late')]
state.update({'style':'PhysicalAttack','freeze':.24,'view':0})
stage={'index':0,'shot':False,'time':time.monotonic()}
def tick(delta):
    elapsed=time.monotonic()-stage['time']
    age,view,label=shots[stage['index']]
    if elapsed>1.5 and not stage['shot']:
        unreal.AutomationLibrary.take_high_res_screenshot(1600,1000,str(Path('D:/Projects/celestAbyss/tmp')/('physical-buff-'+label+'.png')))
        stage.update({'shot':True,'time':time.monotonic()})
    elif elapsed>2. and stage['shot']:
        if stage['index']+1<len(shots):
            stage.update({'index':stage['index']+1,'shot':False,'time':time.monotonic()})
            age,view,label=shots[stage['index']];state.update({'freeze':age,'view':view})
        else:
            state.update({'freeze':None,'view':0,'time':0.,'speed':1.})
            unreal.unregister_slate_post_tick_callback(unreal._celest_physical_review)
            unreal.log('[CelestPhysicalBuff] Three views and fade captured; red draft loop restored.')
unreal._celest_physical_review=unreal.register_slate_post_tick_callback(tick)
