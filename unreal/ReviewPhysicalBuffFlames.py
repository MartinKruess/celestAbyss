"""Capture flame detail and a temporary blue tint, then restore the red loop."""
import time
from pathlib import Path
import unreal

gallery=unreal._celest_physical_gallery
state=gallery['state']
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if editor.get_game_world():raise RuntimeError('Stop PIE before effect review.')
old=getattr(unreal,'_celest_physical_review',None)
if old:
    try:unreal.unregister_slate_post_tick_callback(old)
    except Exception:pass
red=dict(gallery['fx'].PRESETS['PhysicalAttack'])
shots=[(.58,0,'flames-main',False),(.58,1,'flames-side',False),
       (.58,2,'flames-top',False),(.58,0,'flames-blue',True)]
stage={'index':0,'shot':False,'time':time.monotonic()}

def select():
    age,view,label,blue=shots[stage['index']]
    preset=gallery['fx'].PRESETS['PhysicalAttack']
    preset.update({'tint':(.30,1.15,3.2),'halo':(.15,.55,2.2)} if blue else red)
    gallery['tick'].last_style=None
    state.update({'style':'PhysicalAttack','freeze':age,'view':view})

def tick(delta):
    elapsed=time.monotonic()-stage['time']
    if elapsed>1.5 and not stage['shot']:
        label=shots[stage['index']][2]
        unreal.AutomationLibrary.take_high_res_screenshot(1600,1000,
            str(Path('D:/Projects/celestAbyss/tmp')/('physical-buff-'+label+'.png')))
        stage.update({'shot':True,'time':time.monotonic()})
    elif elapsed>2 and stage['shot']:
        if stage['index']+1<len(shots):
            stage.update({'index':stage['index']+1,'shot':False,'time':time.monotonic()})
            select()
        else:
            gallery['fx'].PRESETS['PhysicalAttack'].update(red)
            gallery['tick'].last_style=None
            state.update({'freeze':None,'view':0,'time':0.,'speed':1.})
            unreal.unregister_slate_post_tick_callback(unreal._celest_physical_review)
            unreal.log('[CelestPhysicalBuff] Flame detail and temporary blue tint captured; red loop restored.')

select()
unreal._celest_physical_review=unreal.register_slate_post_tick_callback(tick)
