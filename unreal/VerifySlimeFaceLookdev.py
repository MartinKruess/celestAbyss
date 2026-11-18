"""Verify the saved expression board and the wild/age visibility boundary."""
import json
from pathlib import Path
import unreal as u
ROOT=Path(__file__).resolve().parents[1]
E=u.MaterialEditingLibrary
assert u.SystemLibrary.get_console_variable_int_value('r.Substrate')==1
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert levels.load_level('/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev')
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
by_label={a.get_actor_label():a for a in actors}
assert len(actors)==73,len(actors)
assert sum(a.get_actor_label().startswith('Face Review Light ') for a in actors)==5
for family in ['Blue','Poison','Metal','Water']:
    for index,name in enumerate(['Friendly','Angry','Happy','Uncomfortable']):
        actor=by_label['Face Review '+family+' '+name]
        material=actor.static_mesh_component.get_material(0)
        assert E.get_material_instance_scalar_parameter_value(material,'FaceVisible')==1.
        assert E.get_material_instance_scalar_parameter_value(material,'FaceExpression')==float(index)
        assert abs(actor.get_actor_rotation().yaw+90.)<.001
        counts=[c.get_instance_count() for c in actor.get_components_by_class(u.InstancedStaticMeshComponent)]
        assert counts==([30,8] if family=='Poison' else [30] if family=='Water' else [])
for name,visible in [('Wild Level 50',0.),('Pet Level 9',0.),('Pet Level 10',1.)]:
    material=by_label['Face Review '+name].static_mesh_component.get_material(0)
    assert E.get_material_instance_scalar_parameter_value(material,'FaceVisible')==visible
wild=by_label['Slime Lookdev Main Original Blue'].static_mesh_component.get_material(0)
assert wild.get_path_name().startswith('/Game/Creatures/Slimes/Prototype/')
assert not any((' Auge ' in a.get_actor_label() or ' Iris ' in a.get_actor_label()) and a.get_actor_label().startswith('Metal Review ') for a in actors)
statistics={}
for family in ['Blue','Poison','Metal','Water']:
    material=u.load_asset('/Game/Creatures/Slimes/Lookdev/Faces/M_Face_'+family)
    expressions=list(E.get_material_expressions(material))
    assert sum(isinstance(e,u.MaterialExpressionCustom) and str(e.get_editor_property('description'))=='Surface Slime Face' for e in expressions)==1
    assert any(isinstance(e,u.MaterialExpressionLocalPosition) and e.get_editor_property('included_offsets')==u.PositionIncludedOffsets.EXCLUDE_OFFSETS for e in expressions)
    assert any(isinstance(e,u.MaterialExpressionScalarParameter) and str(e.get_editor_property('parameter_name'))=='FaceVisible' and e.get_editor_property('default_value')==0. for e in expressions)
    E.recompile_material(material)
    stats=E.get_statistics(material)
    assert stats.num_vertex_shader_instructions>0 and stats.num_pixel_shader_instructions>0
    statistics[family]=str(stats)
report={'freshRenderingEditor':True,'actors':73,'families':4,'expressionsPerFamily':4,
        'wildFaceless':True,'under10Faceless':True,'pet10HasFace':True,'buttonEyesRemoved':True,
        'runtimeBound':False,'materialStatistics':statistics}
(ROOT/'output/slime-face-lookdev/saved-asset-verification.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
u.SystemLibrary.execute_console_command(u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(),'MAP CHECK')
u.log('SLIME_FACE_SAVED_ASSETS_VERIFIED')
if '-CaptureSlimeFaces' in u.SystemLibrary.get_command_line():
    import runpy
    runpy.run_path(str(ROOT/'unreal/CaptureSlimeFaceLookdev.py'))
else:u.SystemLibrary.quit_editor()
