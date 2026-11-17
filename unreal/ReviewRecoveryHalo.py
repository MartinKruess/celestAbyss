"""Capture persistent halo and both alternating spray pulses, then resume."""
import time,json
from pathlib import Path
import unreal
out=Path('D:/Projects/celestAbyss/tmp/recovery-halo');out.mkdir(exist_ok=True)
draft=unreal._celest_recovery_halo
shots=[(1.5,'halo-only'),(3.10,'pulse-left-hip'),(6.10,'pulse-right-hip')]
state={'i':0,'shot':False,'at':time.monotonic()}
def select():draft['state']['freeze']=shots[state['i']][0]
def tick(delta):
    elapsed=time.monotonic()-state['at']
    if not state['shot'] and elapsed>.4:
        unreal.AutomationLibrary.take_high_res_screenshot(960,800,str(out/(shots[state['i']][1]+'.png')))
        state.update(shot=True,at=time.monotonic())
    elif state['shot'] and elapsed>.4:
        if state['i']+1<len(shots):state.update(i=state['i']+1,shot=False,at=time.monotonic());select()
        else:
            draft['state']['freeze']=None
            unreal.unregister_slate_post_tick_callback(unreal._celest_recovery_halo_review)
            (out/'review.json').write_text(json.dumps({'shots':shots,'duration':15,'tickSeconds':3,'visualLeadSeconds':.4,'spraySeconds':1.,'crossesPerPulse':2,'ringDiameterCm':28,'ringTubeThicknessFactor':2,'upperCrossLoweredCm':18,'headAnchored':True}))
select();unreal._celest_recovery_halo_review=unreal.register_slate_post_tick_callback(tick)
