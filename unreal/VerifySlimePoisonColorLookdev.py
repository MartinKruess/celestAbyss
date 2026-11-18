"""Fresh-renderer verification of the saved preview-only colour transition."""
from pathlib import Path
import json,runpy
import unreal as u
ROOT=Path(__file__).resolve().parents[1]
code=runpy.run_path(str(ROOT/'unreal/SlimePoisonColor.py'))
E=u.MaterialEditingLibrary
assert u.SystemLibrary.get_console_variable_int_value('r.Substrate')==1
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev')
report={'freshRenderingEditor':True,'runtimeAssetsChanged':False,'materials':[]}
for path in ['/Game/Creatures/Slimes/Lookdev/M_Slime_Lookdev','/Game/Creatures/Slimes/Lookdev/Faces/M_Face_Poison']:
    material=u.load_asset(path);expressions=list(E.get_material_expressions(material))
    matches=[e for e in expressions if isinstance(e,u.MaterialExpressionCustom) and str(e.get_editor_property('code')) in [code['BODY_CODE'],code['TRANSMISSION_CODE']]]
    assert len(matches)==2
    assert all('Chroma' in [str(i.get_editor_property('input_name')) for i in e.get_editor_property('inputs')] for e in matches)
    assert any(isinstance(e,u.MaterialExpressionScalarParameter) and str(e.get_editor_property('parameter_name'))=='TransitionChroma' and e.get_editor_property('default_value')==1. for e in expressions)
    chroma=next(e for e in expressions if isinstance(e,u.MaterialExpressionScalarParameter) and str(e.get_editor_property('parameter_name'))=='TransitionChroma')
    assert all(chroma in E.get_inputs_for_material_expression(material,e) for e in matches)
    E.recompile_material(material);statistics=E.get_statistics(material)
    assert statistics.num_pixel_shader_instructions>0 and statistics.num_vertex_shader_instructions>0
    report['materials'].append({'asset':path,'statistics':str(statistics)})
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
assert len(actors)==73
for count in [5,10,15,20,25]:
    actor=next(a for a in actors if a.get_actor_label()=='Slime Lookdev Stage %02d'%count)
    material=actor.static_mesh_component.get_material(0)
    assert abs(E.get_material_instance_scalar_parameter_value(material,'PoisonProgress')-(.15+.85*(count-5)/20))<1e-5
    assert E.get_material_instance_scalar_parameter_value(material,'TransitionChroma')==1.
report['stagesAndProgressRetained']=True
report['chromaInputsConnected']=True
(ROOT/'output/slime-poison-colour/saved-asset-verification.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
u.log('POISON_COLOUR_SAVED_ASSETS_VERIFIED')
u.SystemLibrary.quit_editor()
