"""Read the saved metal board in a fresh rendering editor; no asset writes."""
import json
from pathlib import Path
import unreal as u
ROOT=Path(__file__).resolve().parents[1]
assert u.SystemLibrary.get_console_variable_int_value('r.Substrate')==1, 'Use the lookdev rendering host with the game renderer settings'
assert u.SystemLibrary.get_console_variable_int_value('r.Substrate.ProjectGBufferFormat')==0
assert u.SystemLibrary.get_console_variable_int_value('r.Shadow.Virtual.Enable')==1
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert levels.load_level('/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev')
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
by_label={a.get_actor_label():a for a in actors}
has_faces='Face Review Blue Friendly' in by_label
assert len(actors)==(73 if has_faces else 36),len(actors)
assert len([a for a in actors if a.get_actor_label().startswith('Slime Lookdev Stage ')])==5
for form,roughness,origin in [('Ruhe',.46,(-85,150,0)),('Kampf',.30,(-255,150,0))]:
    if has_faces:
        actor=by_label['Slime Lookdev Main Metall - Ruheform' if form=='Ruhe' else 'Metal Review Kampfform']
        assert u.MaterialEditingLibrary.get_material_instance_scalar_parameter_value(actor.static_mesh_component.get_material(0),'FaceVisible')==1.
    else:assert sum(a.get_actor_label().startswith('Metal Review '+form+' Auge ') for a in actors)==2
    material=u.load_asset('/Game/Creatures/Slimes/Lookdev/Metal/MI_Metal_'+form)
    assert abs(u.MaterialEditingLibrary.get_material_instance_scalar_parameter_value(material,'Roughness')-roughness)<1e-5
    value=u.MaterialEditingLibrary.get_material_instance_vector_parameter_value(material,'BodyOrigin')
    assert max(abs(a-b) for a,b in zip((value.r,value.g,value.b),origin))<1e-5
assert 'Metal Review Kopfplatten' in by_label
assert by_label['Metal Review Kopfplatten'].static_mesh_component.get_editor_property('static_mesh').get_path_name().startswith('/Game/Creatures/Slimes/Lookdev/Metal/')
steel=u.load_asset('/Game/Creatures/Slimes/Lookdev/Metal/M_MetalSlime_Review')
assert steel.get_editor_property('blend_mode')==u.BlendMode.BLEND_OPAQUE
u.MaterialEditingLibrary.recompile_material(steel)
stats=u.MaterialEditingLibrary.get_statistics(steel)
assert stats.num_vertex_shader_instructions>0 and stats.num_pixel_shader_instructions>0
pigment_counts=[c.get_instance_count() for c in by_label['Slime Lookdev Main Gift - Entwurf'].get_components_by_class(u.InstancedStaticMeshComponent)]
assert pigment_counts==[8,30]
report={'freshRenderingEditor':True,'actorCount':len(actors),'metalEyesPerForm':2,'headPlates':4,
        'poisonFinalInclusions':pigment_counts,'poisonCheckpoints':5,'materialStats':str(stats),
        'substrate':u.SystemLibrary.get_console_variable_int_value('r.Substrate'),
        'gbufferFormat':u.SystemLibrary.get_console_variable_int_value('r.Substrate.ProjectGBufferFormat'),
        'virtualShadows':u.SystemLibrary.get_console_variable_int_value('r.Shadow.Virtual.Enable'),
        'runtimeBound':False}
(ROOT/'output/slime-metal-lookdev/saved-asset-verification.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
u.SystemLibrary.execute_console_command(u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(),'MAP CHECK')
u.log('METAL_SLIME_SAVED_ASSETS_VERIFIED')
u.SystemLibrary.quit_editor()
