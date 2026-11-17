import time
from pathlib import Path
import unreal
out=Path('D:/Projects/celestAbyss/tmp/level-up-draft')
draft=unreal._celest_levelup
shots=[(.25,'circle-start'),(.90,'rising-lights'),(1.35,'announcement'),(1.65,'full-effect'),(2.1,'lights-fading'),(2.4,'heading-tail'),(3.15,'heading-extended')]
state={'i':0,'shot':False,'at':time.monotonic()}
draft['state']['freeze']=shots[0][0]
def tick(delta):
    elapsed=time.monotonic()-state['at']
    if not state['shot'] and elapsed>.45:
        unreal.AutomationLibrary.take_high_res_screenshot(1100,1000,str(out/(shots[state['i']][1]+'.png')))
        state.update(shot=True,at=time.monotonic())
    elif state['shot'] and elapsed>.45:
        if state['i']+1<len(shots):
            state.update(i=state['i']+1,shot=False,at=time.monotonic());draft['state']['freeze']=shots[state['i']][0]
        else:
            draft['state']['freeze']=None
            unreal.unregister_slate_post_tick_callback(unreal._celest_levelup_review)
unreal._celest_levelup_review=unreal.register_slate_post_tick_callback(tick)
