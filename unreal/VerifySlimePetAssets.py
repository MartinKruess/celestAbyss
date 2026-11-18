"""Fresh-rendering verification and comparison captures of production pet surfaces."""
from pathlib import Path
import json,runpy
import unreal as u
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'output/slime-pet-runtime'
DEST='/Game/Creatures/Slimes/Pets/'
E=u.MaterialEditingLibrary
assert u.SystemLibrary.get_console_variable_int_value('r.Substrate')==1
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev')
registry=u.AssetRegistryHelpers.get_asset_registry();report={'freshRenderingEditor':True,'assets':[]}
for path in u.EditorAssetLibrary.list_assets(DEST,True,False):
    asset=u.load_asset(path);package=path.split('.')[0]
    dependencies=registry.get_dependencies(package,u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True))
    assert dependencies is not None,package
    assert not any('/Lookdev/' in str(p) for p in dependencies),(path,dependencies)
    item={'asset':path,'dependencies':[str(p) for p in dependencies]}
    if isinstance(asset,u.Material):
        E.recompile_material(asset);stats=E.get_statistics(asset)
        assert stats.num_vertex_shader_instructions>0 and stats.num_pixel_shader_instructions>0
        item['statistics']=str(stats)
    if isinstance(asset,u.MaterialInstanceConstant):
        assert E.get_material_instance_scalar_parameter_value(asset,'FaceVisible')==0.
        assert asset.get_editor_property('parent').get_path_name().startswith(DEST)
    report['assets'].append(item)
assert len(report['assets'])==10
poison=u.load_asset(DEST+'M_Pet_Poison')
codes=runpy.run_path(str(ROOT/'unreal/SlimePoisonColor.py'))
assert sum(isinstance(e,u.MaterialExpressionCustom) and str(e.get_editor_property('code')) in [codes['BODY_CODE'],codes['TRANSMISSION_CODE']] for e in E.get_material_expressions(poison))==2
for actor in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
    label=actor.get_actor_label()
    if not label.startswith('Face Review '):continue
    family=next((f for f in ['Blue','Poison','Metal','Water'] if label.startswith('Face Review '+f+' ')),None)
    if label.startswith('Face Review Wild ') or label.startswith('Face Review Pet '):family='Blue'
    if not family:continue
    c=actor.static_mesh_component;old=c.get_material(0)
    material=c.create_dynamic_material_instance(0,u.load_asset(DEST+'MI_Pet_'+family))
    for key in ['FaceVisible','FaceExpression','FaceLight','PoisonProgress','PoisonTransmission','FinalForm','CenterOpacity','RimOpacity','InnerLight','Roughness','WobbleCm']:
        if key in [str(k) for k in E.get_scalar_parameter_names(material.get_editor_property('parent'))]:material.set_scalar_parameter_value(key,E.get_material_instance_scalar_parameter_value(old,key))
    for air in actor.get_components_by_class(u.InstancedStaticMeshComponent):
        if family=='Water':air.set_material(0,u.load_asset(DEST+'M_Pet_WaterAir'))
    if 'HeadScutes' in label:c.set_static_mesh(u.load_asset(DEST+'SM_Pet_Metal_HeadScutes'))
(OUT/'asset-verification.json').write_text(json.dumps(report,indent=2))
# Reuse the fixed cameras, writing new runtime-specific proof images. Never save the map.
source=(ROOT/'unreal/CaptureSlimeFaceLookdev.py').read_text().replace("OUT=ROOT/'output/slime-face-lookdev'","OUT=ROOT/'output/slime-pet-runtime'")
exec(compile(source,str(ROOT/'unreal/CaptureSlimeFaceLookdev.py'),'exec'))
