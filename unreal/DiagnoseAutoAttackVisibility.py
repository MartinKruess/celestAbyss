"""Temporary material-only client control. Never resize live Lumen primitives.

The former live scale comparison triggered a LumenMeshCards bounds assertion.
Change size before component registration/spawn instead. Saves no assets.
"""
import unreal,time,json
from pathlib import Path
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
if world is None:raise RuntimeError('A running client is required.')
control_material=unreal.load_asset('/Game/Combat/Materials/M_EnergyOrb')
if control_material is None:raise RuntimeError('Existing opaque energy material is missing.')
classes=[unreal.load_class(None,'/Script/CelestFrontendApi.'+kind) for kind in ['CelestCharacter','CelestMagicProjectile']]
started=time.monotonic();state={'handle':None,'phase':None,'originals':{},'last':-1}
report={'phases':[], 'errors':[]}
output=Path('D:/Projects/celestAbyss/tmp/auto-attack-visibility-control.json')

def restore():
    for component,material in state['originals'].values():
        try:
            if unreal.SystemLibrary.is_valid(component):component.set_material(0,material)
        except Exception:pass

def tick(delta):
    try:
        age=time.monotonic()-started
        phase='control_small' if age<10 else 'restored'
        if phase!=state['phase']:
            state['phase']=phase;report['phases'].append({'phase':phase,'time':age})
            unreal.log('[CelestVisibilityControl] '+phase)
            unreal.SystemLibrary.print_string(world,'VFX-Pruefung: '+phase,True,True,unreal.LinearColor(1,.6,.05,1),8)
        if phase=='restored':
            restore();unreal.unregister_slate_post_tick_callback(state['handle'])
            output.write_text(json.dumps(report,indent=2));return
        for cls in classes:
            for actor in unreal.GameplayStatics.get_all_actors_of_class(world,cls):
                for component in actor.get_components_by_class(unreal.StaticMeshComponent):
                    if component.get_name() not in ['MagicChargeOrb','EnergyOrb']:continue
                    key=component.get_path_name()
                    if key not in state['originals']:
                        state['originals'][key]=(component,component.get_material(0))
                        component.set_material(0,control_material)
    except Exception as error:
        restore();unreal.unregister_slate_post_tick_callback(state['handle'])
        report['errors'].append(str(error));output.write_text(json.dumps(report,indent=2))
        unreal.log_error('[CelestVisibilityControl] '+str(error))

state['handle']=unreal.register_slate_post_tick_callback(tick)
