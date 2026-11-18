"""Read back and compile the saved comparison assets in a fresh rendering editor."""
from pathlib import Path
import json
import unreal as u
root=Path(__file__).resolve().parents[1]
E=u.MaterialEditingLibrary
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert levels.load_level('/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev')
materials=[]
for name in ['M_Slime_Lookdev','M_Poison_Droplets','M_Jelly_AirBubbles']:
    material=u.load_asset('/Game/Creatures/Slimes/Lookdev/'+name)
    expressions=list(E.get_material_expressions(material))
    if name=='M_Slime_Lookdev':
        assert sum(isinstance(e,u.MaterialExpressionThinTranslucentMaterialOutput) for e in expressions)==1
    E.recompile_material(material)
    materials.append({'name':name,'expressions':len(expressions),'stats':str(E.get_statistics(material))})
for count in [5,10,15,20,25]:
    mi=u.load_asset('/Game/Creatures/Slimes/Lookdev/MI_Review_Poison%02d'%count)
    assert E.get_material_instance_scalar_parameter_value(mi,'FinalForm')==(1. if count==25 else 0.)
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
counts={a.get_actor_label():[c.get_instance_count() for c in a.get_components_by_class(u.InstancedStaticMeshComponent)] for a in actors if a.get_components_by_class(u.InstancedStaticMeshComponent) and a.get_actor_label()!='Slime Lookdev Main Beeren - Farbreferenz' and not a.get_actor_label().startswith('Face Review ')}
assert len(counts)==6 and all(len(v)==2 for v in counts.values())
assert counts['Slime Lookdev Main Gift - Entwurf']==[8,30]
assert counts['Slime Lookdev Stage 25']==[8,30]
pigment=u.load_asset('/Game/Creatures/Slimes/Lookdev/M_Poison_Droplets')
assert pigment.get_editor_property('blend_mode')==u.BlendMode.BLEND_TRANSLUCENT
assert pigment.get_editor_property('shading_model')==u.MaterialShadingModel.MSM_UNLIT
(root/'output/slime-lookdev/saved-asset-verification.json').write_text(json.dumps({'materials':materials,'inclusions':counts,'finalFormOnlyAt25':True,'freshRenderingEditor':True},indent=2),encoding='utf-8')
u.log('SLIME_VOLUME_SAVED_ASSETS_VERIFIED')
u.SystemLibrary.quit_editor()
