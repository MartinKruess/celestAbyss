"""Export approved lookdev surfaces as self-contained production pet assets.

Run in the rendering SlimeLookdevHost; never edits the comparison materials.
"""
from pathlib import Path
import json,runpy
import unreal as u

ROOT=Path(__file__).resolve().parents[1]
DEST='/Game/Creatures/Slimes/Pets'
E=u.MaterialEditingLibrary; A=u.EditorAssetLibrary
assert u.SystemLibrary.get_console_variable_int_value('r.Substrate')==1
templates={'Blue':'/Game/Creatures/Slimes/Prototype/MI_Slime_Blue',
           'Poison':'/Game/Creatures/Slimes/Poison/MI_Slime_Poison',
           'Metal':'/Game/Creatures/Slimes/Lookdev/Metal/MI_Metal_Ruhe',
           'Water':'/Game/Creatures/Slimes/Lookdev/Water/MI_WaterSlime_Review'}
results={}
for family,template in templates.items():
    name='M_Pet_'+family
    master=u.load_asset(DEST+'/'+name) or A.duplicate_asset('/Game/Creatures/Slimes/Lookdev/Faces/M_Face_'+family,DEST+'/'+name)
    assert master
    if family=='Metal':
        # Body-local motion follows actor rotation and level-dependent scale.
        motions=[n for n in E.get_material_expressions(master) if isinstance(n,u.MaterialExpressionCustom) and [str(i.get_editor_property('input_name')) for i in n.get_editor_property('inputs')] in [['P','T'],['P','T','Dent']]]
        assert len(motions)==1
        if len(motions[0].get_editor_property('inputs'))==2:
            entries=list(motions[0].get_editor_property('inputs'))
            entry=u.CustomInput();entry.set_editor_property('input_name','Dent');entries.append(entry)
            motions[0].set_editor_property('inputs',entries)
            motions[0].set_editor_property('code','''
float a=smoothstep(0.,12.,P.z);
float3 wobble=a*float3(.65*sin(T*.85+P.z*.035)+.18*sin(T*1.27+P.y*.025),
 .48*sin(T*.73+P.x*.03),.32*sin(T*.94+P.x*.025+P.y*.02));
float deformation=saturate(Dent)*smoothstep(8.,40.,P.x)*exp(-P.y*P.y/850.-(P.z-35.)*(P.z-35.)/550.);
return wobble+float3(-23.*deformation,0,2.2*deformation);
''')
            dent=E.create_material_expression(master,u.MaterialExpressionScalarParameter)
            dent.set_editor_property('parameter_name','ImpactDent');dent.set_editor_property('default_value',0.)
            assert E.connect_material_expressions(dent,'',motions[0],'Dent')
        local=next((n for n in E.get_inputs_for_material_expression(master,motions[0]) if isinstance(n,u.MaterialExpressionLocalPosition)),None) or E.create_material_expression(master,u.MaterialExpressionLocalPosition)
        local.set_editor_property('included_offsets',u.PositionIncludedOffsets.EXCLUDE_OFFSETS)
        assert E.connect_material_expressions(local,'',motions[0],'P')
        transform=E.get_material_property_input_node(master,u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
        if not isinstance(transform,u.MaterialExpressionTransform):transform=E.create_material_expression(master,u.MaterialExpressionTransform)
        transform.set_editor_property('transform_source_type',u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
        transform.set_editor_property('transform_type',u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
        assert E.connect_material_expressions(motions[0],'',transform,str(E.get_material_expression_input_names(transform)[0]))
        assert E.connect_material_property(transform,'',u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    if family=='Poison':runpy.run_path(str(ROOT/'unreal/SlimeDensity.py'))['apply'](master)
    E.recompile_material(master);assert A.save_loaded_asset(master,False)
    mi=u.load_asset(DEST+'/MI_Pet_'+family) or A.duplicate_asset(template,DEST+'/MI_Pet_'+family)
    E.set_material_instance_parent(mi,master)
    for key,value in [('FaceVisible',0.),('FaceExpression',0.)]:E.set_material_instance_scalar_parameter_value(mi,key,value)
    if family=='Poison':
        E.set_material_instance_vector_parameter_value(mi,'FaceEyeTint',u.LinearColor(.28,.38,.025,1))
        E.set_material_instance_scalar_parameter_value(mi,'TransitionChroma',1.)
    elif family=='Metal':E.set_material_instance_vector_parameter_value(mi,'FaceEyeTint',u.LinearColor(.06,.24,.32,1))
    E.update_material_instance(mi);assert A.save_loaded_asset(mi,False)
    results[family]={'master':master.get_path_name(),'instance':mi.get_path_name(),'statistics':str(E.get_statistics(master))}
air=u.load_asset(DEST+'/M_Pet_WaterAir') or A.duplicate_asset('/Game/Creatures/Slimes/Lookdev/Water/M_WaterAir_Review',DEST+'/M_Pet_WaterAir')
E.recompile_material(air);assert A.save_loaded_asset(air,False)
plates=u.load_asset(DEST+'/SM_Pet_Metal_HeadScutes') or A.duplicate_asset('/Game/Creatures/Slimes/Lookdev/Metal/SM_Metal_HeadScutes',DEST+'/SM_Pet_Metal_HeadScutes')
plates.set_material(0,u.load_asset(DEST+'/MI_Pet_Metal'));assert A.save_loaded_asset(plates,False)
registry=u.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous([DEST],True)
for path in A.list_assets(DEST,True,False):
    dependencies=registry.get_dependencies(path.split('.')[0],u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True)) or []
    assert not any('/Lookdev/' in str(d) for d in dependencies),(path,dependencies)
out=ROOT/'output/slime-pet-runtime';out.mkdir(parents=True,exist_ok=True)
(out/'asset-build.json').write_text(json.dumps(results,indent=2))
u.SystemLibrary.quit_editor()
