"""Revise only the attack interval and its local impact dent in the open review."""
from pathlib import Path
import json
import runpy
import unreal as u

root=Path(__file__).resolve().parents[1]
motion=runpy.run_path(str(root/'unreal/SlimeMotion.py'))
dest='/Game/Creatures/Slimes/Prototype'
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world(), 'Stop the preview simulation before editing'
if editor.get_editor_world().get_name()!='L_SlimeReview':
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(dest+'/L_SlimeReview')
assert editor.get_editor_world().get_name()=='L_SlimeReview'
edit=u.MaterialEditingLibrary
material=u.load_asset(dest+'/M_Slime_Jelly')
assert material
# Discover actual saved graph objects by outer material, without guessed object paths.
def belongs_to_material(obj):
    outer=obj.get_outer()
    while outer:
        if outer==material:
            return True
        outer=outer.get_outer()
    return False

expressions=[obj for obj in u.ObjectIterator(u.MaterialExpression) if belongs_to_material(obj)]
wobble=next(obj for obj in expressions if isinstance(obj,u.MaterialExpressionCustom))
inputs=list(wobble.get_editor_property('inputs'))
if not any(str(p.get_editor_property('input_name'))=='Dent' for p in inputs):
    pin=u.CustomInput();pin.set_editor_property('input_name','Dent');inputs.append(pin)
    wobble.set_editor_property('inputs',inputs)
parameter=next((obj for obj in expressions if isinstance(obj,u.MaterialExpressionScalarParameter)
                and str(obj.get_editor_property('parameter_name'))=='ImpactDent'),None)
if not parameter:
    parameter=edit.create_material_expression(material,u.MaterialExpressionScalarParameter,-600,1150)
    parameter.set_editor_property('parameter_name','ImpactDent')
parameter.set_editor_property('default_value',0.)
assert edit.connect_material_expressions(parameter,'',wobble,'Dent')
wobble.set_editor_property('code',motion['WOBBLE_CODE'])
edit.recompile_material(material)
assert u.EditorAssetLibrary.save_loaded_asset(material,False)
sequence=u.load_asset(dest+'/LS_SlimeReview')
actor=next(a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
           if a.get_actor_label()=='Slime Review Blue wild slime')
binding=next(b for b in sequence.get_bindings() if b.get_name()==actor.get_actor_label() or b.get_tracks())
transform=next(t for t in binding.get_tracks() if isinstance(t,u.MovieScene3DTransformTrack))
section=transform.get_sections()[0]
channels=section.get_all_channels()
# Preserve idle, ordinary hopping and the death section exactly as authored.
for channel in channels:
    for key in list(channel.get_keys()):
        frame=key.get_time(u.MovieSceneTimeUnit.DISPLAY_RATE).frame_number.value
        if 210<=frame<=318:
            channel.remove_key(key)
for frame in range(210,319):
    xyz,scale=motion['pose'](frame/60.)
    for channel,value in zip(channels,(*xyz,0,0,0,*scale),strict=True):
        channel.add_key(u.FrameNumber(frame),float(value),0.,u.MovieSceneTimeUnit.DISPLAY_RATE,u.MovieSceneKeyInterpolation.LINEAR)
for child in list(sequence.get_bindings()):
    if child.get_name()=='Slime Impact Material':
        child.remove()
component=sequence.add_possessable(actor.static_mesh_component)
component.set_name('Slime Impact Material');component.set_parent(binding)
track=component.add_track(u.MovieSceneComponentMaterialTrack);track.set_material_index(0)
parameters=track.add_section();parameters.set_range(0,480)
parameter_info=u.MaterialParameterInfo(name='ImpactDent')
rate=sequence.get_tick_resolution()
for frame in [0,*range(210,319),479]:
    tick=u.FrameNumber(round(frame*rate.numerator/(60*rate.denominator)))
    parameters.add_scalar_parameter_key(parameter_info,tick,motion['dent'](frame/60.),'','',u.MovieSceneKeyInterpolation.LINEAR)
assert u.EditorAssetLibrary.save_loaded_asset(sequence,False)
attack_path=dest+'/LS_SlimeAttackReview'
attack=u.load_asset(attack_path)
if not attack:
    attack=u.AssetToolsHelpers.get_asset_tools().duplicate_asset('LS_SlimeAttackReview',dest,sequence)
assert attack
attack.set_playback_start(210);attack.set_playback_end(319)
assert u.EditorAssetLibrary.save_loaded_asset(attack,False)
if '-run=' not in u.SystemLibrary.get_command_line().lower():
    u.LevelSequenceEditorBlueprintLibrary.open_level_sequence(sequence)
    u.LevelSequenceEditorBlueprintLibrary.set_current_time(258)
eye=u.Vector(195,-340,180)
editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(45,0,68)))
report={'attackFrames':[210,318],'forwardCm':105,'outboundArcCm':90,'reboundArcCm':44,
        'frontDentMaxCm':23,'frontAxis':'+X','returnPositionCm':[0,0,.25],
        'scope':'visual attack revision only; idle, ordinary hop and death preserved'}
(root/'tmp/slime-attack-update.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
u.log('SLIME_ATTACK_UPDATED '+json.dumps(report))
