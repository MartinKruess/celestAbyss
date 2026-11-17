"""Capture each family plus side/top magic shield views, then resume real time."""
import time
from pathlib import Path
import unreal

state=unreal._celest_buff_gallery
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world=editor.get_editor_world()
unreal.SystemLibrary.execute_console_command(world,'ShowFlag.Billboard 0')
shots=[('PhysicalAttack',.18,0),('PhysicalGuard',.18,0),('MagicAttack',.18,0),
       ('MagicGuard',.18,0),('Movement',.32,0),('MagicGuard',.18,1),('MagicGuard',.18,2)]
stage={'index':0,'shot':False,'time':time.monotonic()}
state.update({'style':shots[0][0],'freeze':shots[0][1],'view':0})
def tick(delta):
    elapsed=time.monotonic()-stage['time']
    index=stage['index']
    style,age,view=shots[index]
    if elapsed>2. and not stage['shot']:
        filename='self-buff-'+style+('-side' if view==1 else '-top' if view==2 else '')+'.png'
        unreal.AutomationLibrary.take_high_res_screenshot(1600,1000,str(Path('D:/Projects/celestAbyss/tmp')/filename))
        stage['shot']=True;stage['time']=time.monotonic()
    elif elapsed>3. and stage['shot']:
        if index+1<len(shots):
            index+=1
            stage.update({'index':index,'shot':False,'time':time.monotonic()})
            style,age,view=shots[index]
            state.update({'style':style,'freeze':age,'view':view})
        else:
            state.update({'style':None,'freeze':None,'view':0,'time':0.,'speed':1.})
            unreal.unregister_slate_post_tick_callback(unreal._celest_buff_family_review)
            unreal.log('[CelestSelfBuff] Seven rendering views captured; five-family real-time loop restored.')
unreal._celest_buff_family_review=unreal.register_slate_post_tick_callback(tick)
