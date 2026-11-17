"""Review one red physical buff against the user's warrior reference."""
import importlib.util
import json
from pathlib import Path
import runpy
import unreal
ROOT=Path(__file__).parent
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if editor.get_game_world():raise RuntimeError('Stop PIE before reviewing the physical buff.')
for key in ('_celest_buff_gallery_tick','_celest_movement_review','_celest_physical_review'):
    old=getattr(unreal,key,None)
    if old:
        try:unreal.unregister_slate_post_tick_callback(old)
        except Exception:pass
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not any(a.get_actor_label()=='Self buff draft - editor preview only' for a in actors.get_all_level_actors()):
    runpy.run_path(str(ROOT/'PreviewSelfBuffGesture.py'),run_name='__physical_scene__')
runpy.run_path(str(ROOT/'BuildPhysicalBuffMaterials.py'),run_name='__physical_materials__')
gallery=runpy.run_path(str(ROOT/'PreviewSelfBuffFamilies.py'),run_name='__physical_gallery__')
spec=importlib.util.spec_from_file_location('celest_physical_buff',ROOT/'PhysicalBuffEffect.py')
physical=importlib.util.module_from_spec(spec);spec.loader.exec_module(physical)
fx=gallery['fx'];fx.MAX_BEAMS=physical.MAX_BEAMS;fx.MAX_CARDS=physical.MAX_CARDS
for name,c in gallery['components'].items():
    count=fx.MAX_BEAMS if name in ('Core','Halo') else fx.MAX_CARDS
    c.clear_instances();c.add_instances([gallery['empty']]*count,False,False,False)
original=fx.sample
fx.sample=lambda style,age,anchors=None:physical.sample(age,fx.Frame) if style=='PhysicalAttack' else original(style,age,anchors)
fx.PRESETS['PhysicalAttack'].update({'duration':physical.DURATION,'label':'PHYSICAL / FILAMENT FLAMES - DRAFT 5','tint':(3.2,.85,.48),'halo':(2.2,.38,.20)})
for name,material in [('Wisp','M_PhysicalBuffVeil'),('Star','M_PhysicalBuffEmber')]:
    source=unreal.load_asset('/Game/Combat/SelfBuffs/Drafts/'+material)
    dynamic=unreal.MaterialLibrary.create_dynamic_material_instance(gallery['world'],source)
    assert dynamic,material
    gallery['components'][name].set_material(0,dynamic);gallery['materials'][name]=dynamic
state=gallery['state']
state.update({'style':'PhysicalAttack','time':0.,'freeze':None,'speed':1.,'view':0,'cycle':2.5,'body_pose_time':None})
brace=unreal.load_asset('/Game/Combat/Animations/Prototypes/A_PhysicalBuffBrace_Draft')
if brace:gallery['component'].set_animation(brace)
# Hide the text actor and editor sprites so the aura height and feet stay visible.
gallery['title'].set_is_temporarily_hidden_in_editor(True)
for actor in actors.get_all_level_actors():
    for sprite in actor.get_components_by_class(unreal.BillboardComponent):sprite.set_visibility(False)
# Tilt the flame card axes outward too; moving vertical cards alone hid the drift.
original_batches=gallery['batches']
def batches(frame,camera_position):
    result=original_batches(frame,camera_position)
    for name in ('Wisp','Star','Glow'):
        for transform in result[name]:
            normal=camera_position-transform.translation
            if name=='Wisp':
                position=transform.translation
                radial=unreal.Vector(position.x,position.y,0).normal()
                desired_up=unreal.Vector(0,0,.9877)+radial*.1564
                horizontal=unreal.MathLibrary.cross_vector_vector(desired_up,normal)
            else:horizontal=unreal.Vector(-normal.y,normal.x,0)
            transform.rotation=unreal.MathLibrary.make_rot_from_zx(normal,horizontal).quaternion()
    return result
gallery['tick'].__globals__['batches']=batches
unreal._celest_physical_gallery=gallery
gallery['tick'].last_style=None
unreal.SystemLibrary.execute_console_command(gallery['world'],'ShowFlag.Billboard 0')
Path('D:/Projects/celestAbyss/tmp/physical-buff-validation.json').write_text(json.dumps(physical.validate(fx.Frame),indent=2))
unreal.log('[CelestPhysicalBuff] Red body-buff draft ready; isolated editor preview, no gameplay assignment.')
