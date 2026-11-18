"""Verify saved water shading, air geometry, and the retained comparison specimens."""
import json
from pathlib import Path
import unreal as u
ROOT=Path(__file__).resolve().parents[1]
E=u.MaterialEditingLibrary
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert u.SystemLibrary.get_console_variable_int_value('r.Substrate')==1
assert levels.load_level('/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev')
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
by_label={a.get_actor_label():a for a in actors}
has_faces='Face Review Blue Friendly' in by_label
assert len(actors)==(73 if has_faces else 36)
body=by_label['Slime Lookdev Main Beeren - Farbreferenz']
inclusions=body.get_components_by_class(u.InstancedStaticMeshComponent)
assert len(inclusions)==1 and inclusions[0].get_instance_count()==30
layout=json.loads((ROOT/'unreal/ArtSource/Creatures/Slime/poison-inclusions.json').read_text())['air']
octants=set()
for index,p in enumerate(layout):
    result=inclusions[0].get_instance_transform(index,False)
    t=result[1] if isinstance(result,tuple) else result
    assert t
    assert max(abs(a-b) for a,b in zip(t.translation.to_tuple(),p[:3]))<1e-4
    octants.add((p[0]>0,p[1]>0,p[2]>=38))
assert len(octants)==8
mi=body.static_mesh_component.get_material(0)
for key in ['FinalForm','PoisonProgress','PoisonTransmission']:assert E.get_material_instance_scalar_parameter_value(mi,key)==0.
blue=E.get_material_instance_vector_parameter_value(u.load_asset('/Game/Creatures/Slimes/Lookdev/MI_Review_Berry'),'JellyColor')
color=E.get_material_instance_vector_parameter_value(mi,'ReviewColor')
assert max(abs(a-b) for a,b in zip((blue.r,blue.g,blue.b),(color.r,color.g,color.b)))<1e-5
assert body.get_actor_scale3d().to_tuple()==(1.,1.,1.)
assert [c.get_instance_count() for c in by_label['Slime Lookdev Main Gift - Entwurf'].get_components_by_class(u.InstancedStaticMeshComponent)]==[8,30]
assert 'Metal Review Kopfplatten' in by_label
assert sum(a.get_actor_label().startswith('Slime Lookdev Stage ') for a in actors)==5
stats={}
for name in ['M_WaterShell_Review','M_WaterAir_Review']:
    material=u.load_asset('/Game/Creatures/Slimes/Lookdev/Water/'+name)
    E.recompile_material(material)
    statistic=E.get_statistics(material)
    assert statistic.num_vertex_shader_instructions>0 and statistic.num_pixel_shader_instructions>0
    stats[name]=str(statistic)
report={'freshRenderingEditor':True,'actors':len(actors),'airBubbles':30,'occupiedOctants':8,
        'pigments':0,'originalColorAndShape':True,'poisonAndMetalRetained':True,'runtimeBound':False,'materialStats':stats}
(ROOT/'output/slime-water-lookdev/saved-asset-verification.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
u.SystemLibrary.execute_console_command(editor_world:=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(),'MAP CHECK')
u.log('WATER_SLIME_SAVED_ASSETS_VERIFIED')
u.SystemLibrary.quit_editor()
