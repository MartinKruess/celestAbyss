"""Reusable materials and instanced preview renderer for five self-buff families.

No gameplay assignments, weapon poses or changes to existing animation assets.
"""
from pathlib import Path
import importlib.util
import json
import unreal

if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
    raise RuntimeError('Stop PIE before authoring self-buff review assets.')
DEST='/Game/Combat/SelfBuffs/Drafts'
tools=unreal.AssetToolsHelpers.get_asset_tools()
edit=unreal.MaterialEditingLibrary

def material(name,kind):
    path=DEST+'/'+name
    old=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if old:return old
    m=tools.create_asset(name,DEST,unreal.Material,unreal.MaterialFactoryNew())
    m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
    m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('two_sided',True)
    m.set_editor_property('used_with_instanced_static_meshes',True)
    m.set_editor_property('enable_responsive_aa',True)
    tint=edit.create_material_expression(m,unreal.MaterialExpressionVectorParameter,-700,-150)
    tint.set_editor_property('parameter_name','Tint')
    tint.set_editor_property('default_value',unreal.LinearColor(1,1,1,1))
    fade=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-700,50)
    fade.set_editor_property('parameter_name','Fade')
    fade.set_editor_property('default_value',1.)
    if kind=='Beam':
        edit.connect_material_property(tint,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        edit.connect_material_property(fade,'',unreal.MaterialProperty.MP_OPACITY)
    else:
        uv=edit.create_material_expression(m,unreal.MaterialExpressionTextureCoordinate,-700,200)
        age=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-700,350)
        age.set_editor_property('parameter_name','Age')
        age.set_editor_property('default_value',0.)
        node=edit.create_material_expression(m,unreal.MaterialExpressionCustom,-350,80)
        node.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT1)
        pins=[]
        for key in ('UV','Fade','Age'):
            pin=unreal.CustomInput();pin.set_editor_property('input_name',key);pins.append(pin)
        node.set_editor_property('inputs',pins)
        common='float2 p=(UV-.5)*2;float r=length(p);'
        if kind=='Glow':
            code=common+'return (pow(saturate(1-r),3)*.45+exp(-r*r*28)*.55)*Fade;'
        elif kind=='Star':
            code=common+'''float diamond=pow(saturate(1-abs(p.x)*2-abs(p.y)),2);
float rays=pow(saturate(1-abs(p.x)*12),3)*pow(saturate(1-abs(p.y)),3);
rays+=pow(saturate(1-abs(p.y)*12),3)*pow(saturate(1-abs(p.x)),3);
return saturate(diamond*.4+rays)*Fade;'''
        else:
            code=common+'''float wave=sin(p.y*7+Age*18)*.12+sin(p.y*17-Age*23)*.04;
float edge=pow(saturate(1-abs(p.x-wave)*2.4),2);
float feather=pow(saturate(1-p.y*p.y),2);
float breakup=.55+.45*sin(p.y*13+p.x*8-Age*31);
return edge*feather*breakup*Fade;'''
        node.set_editor_property('code',code)
        for key,n in [('UV',uv),('Fade',fade),('Age',age)]:
            if not edit.connect_material_expressions(n,'',node,key):raise RuntimeError('Missing '+key)
        edit.connect_material_property(tint,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        edit.connect_material_property(node,'',unreal.MaterialProperty.MP_OPACITY)
    edit.recompile_material(m)
    if not unreal.EditorAssetLibrary.save_loaded_asset(m,False):raise RuntimeError('Save failed '+name)
    return m

materials={kind:material('M_SelfBuff'+kind,kind) for kind in ('Beam','Glow','Star','Wisp')}
path=DEST+'/BP_SelfBuffReviewRenderer'
bp=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
if not bp:
    factory=unreal.BlueprintFactory()
    factory.set_editor_property('parent_class',unreal.Actor)
    bp=tools.create_asset('BP_SelfBuffReviewRenderer',DEST,unreal.Blueprint,factory)
    subsystem=unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    handles=subsystem.k2_gather_subobject_data_for_blueprint(bp)
    parent=handles[0]
    for name,kind,shape in [('Core','Beam','Cylinder'),('Halo','Beam','Cylinder'),
                             ('Glow','Glow','Plane'),('Star','Star','Plane'),('Wisp','Wisp','Plane')]:
        params=unreal.AddNewSubobjectParams(parent_handle=parent,new_class=unreal.InstancedStaticMeshComponent,blueprint_context=bp)
        handle,failure=subsystem.add_new_subobject(params)
        if str(failure):raise RuntimeError('Cannot add '+name+': '+str(failure))
        subsystem.rename_subobject(handle,unreal.Text(name))
        data=unreal.SubobjectDataBlueprintFunctionLibrary.get_data(handle)
        c=unreal.SubobjectDataBlueprintFunctionLibrary.get_object(data)
        c.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/'+shape))
        c.set_material(0,materials[kind])
        c.set_mobility(unreal.ComponentMobility.MOVABLE)
        c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        c.set_cast_shadow(False)
        c.set_editor_property('can_ever_affect_navigation',False)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    if not unreal.EditorAssetLibrary.save_loaded_asset(bp,False):raise RuntimeError('Renderer save failed')

spec=importlib.util.spec_from_file_location('self_buff_effect_validation',Path(__file__).with_name('SelfBuffEffects.py'))
fx=importlib.util.module_from_spec(spec);spec.loader.exec_module(fx)
report=fx.validate()
Path('D:/Projects/celestAbyss/tmp/self-buff-effects-validation.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestSelfBuff] Five effect families validated; four shared materials and instanced review renderer ready.')
