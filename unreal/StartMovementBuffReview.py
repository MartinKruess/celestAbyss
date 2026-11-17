"""Single movement preview with one simple material opacity control."""
import importlib.util
import json
import runpy
from pathlib import Path
import unreal
ROOT=Path(__file__).parent
if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
    raise RuntimeError('Stop PIE before editing the review.')
for key in ('_celest_buff_family_review','_celest_buff_gallery_tick'):
    handle=getattr(unreal,key,None)
    if handle:
        try:unreal.unregister_slate_post_tick_callback(handle)
        except Exception:pass
runpy.run_path(str(ROOT/'BuildMovementBuffMaterial.py'),run_name='__movement_material__')

gallery=runpy.run_path(str(ROOT/'PreviewSelfBuffFamilies.py'),run_name='__movement_gallery__')
spec=importlib.util.spec_from_file_location('celest_movement_reference',ROOT/'MovementBuffEffect.py')
movement=importlib.util.module_from_spec(spec);spec.loader.exec_module(movement)
fx=gallery['fx'];fx.MAX_BEAMS=movement.MAX_BEAMS;fx.MAX_CARDS=movement.MAX_CARDS
for key,c in gallery['components'].items():
    count=fx.MAX_BEAMS if key in ('Core','Halo') else fx.MAX_CARDS
    c.clear_instances();c.add_instances([gallery['empty']]*count,False,False,False)
original=fx.sample
fx.sample=lambda style,age,anchors=None:movement.sample(age,fx.Frame) if style=='Movement' else original(style,age,anchors)
fx.PRESETS['Movement'].update({'duration':movement.DURATION,'label':'MOVEMENT / SOFT END CURVE','tint':(3.5,2.,.22),'halo':(2.8,1.35,.12)})
mote_material=unreal.load_asset('/Game/Combat/SelfBuffs/Drafts/M_MovementBuffMoteSoft')
stars=gallery['components']['Star']
dynamic=unreal.MaterialLibrary.create_dynamic_material_instance(gallery['world'],mote_material)
if not dynamic:raise RuntimeError('Could not create movement material from '+str(mote_material))
stars.set_material(0,dynamic)
gallery['materials']['Star']=dynamic
gallery['state'].update({'style':'Movement','time':0.,'freeze':None,'speed':1.,'view':0,'flat_ribbons':True,'cycle':1.9})
gallery['tick'].last_style=None
unreal.SystemLibrary.execute_console_command(gallery['world'],'ShowFlag.Billboard 0')
Path('D:/Projects/celestAbyss/tmp/movement-buff-reference-validation.json').write_text(json.dumps(movement.validate(fx.Frame),indent=2))
unreal.log('[CelestMovementBuff] Simple Opacity parameter; no inward force. Movement preview ready.')

