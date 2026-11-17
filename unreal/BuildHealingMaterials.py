"""Separate healing draft master; no existing material or animation is modified."""
import unreal
from pathlib import Path
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'unreal/FrontendApiHost').resolve()
dest='/Game/Combat/Healing/Drafts'
edit=unreal.MaterialEditingLibrary
name='M_HealingVeil'
m=unreal.load_asset(dest+'/'+name)
if m is None:
    m=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,dest,unreal.Material,unreal.MaterialFactoryNew())
    m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
    m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('two_sided',True)
    m.set_editor_property('used_with_instanced_static_meshes',True)
    uv=edit.create_material_expression(m,unreal.MaterialExpressionTextureCoordinate,-600,0)
    tint=edit.create_material_expression(m,unreal.MaterialExpressionVectorParameter,-600,150)
    tint.set_editor_property('parameter_name','Tint');tint.set_editor_property('default_value',unreal.LinearColor(.3,1.5,.2,1))
    fade=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-600,300)
    fade.set_editor_property('parameter_name','Fade');fade.set_editor_property('default_value',.2)
    age=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-600,450)
    age.set_editor_property('parameter_name','Age')
    mask=edit.create_material_expression(m,unreal.MaterialExpressionCustom,-250,0)
    mask.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    pins=[]
    for name in ['UV','Fade','Age']:
        p=unreal.CustomInput();p.set_editor_property('input_name',name);pins.append(p)
    mask.set_editor_property('inputs',pins)
    mask.set_editor_property('code','''float2 p=UV*2-1;
float edge=pow(saturate(1-p.x*p.x),3)*pow(saturate(1-p.y*p.y),1.5);
float flow=.85+.08*sin(UV.y*21+UV.x*9+Age*3)+.07*sin(UV.y*37-UV.x*17+Age*5);
return edge*flow*Fade;''')
    assert edit.connect_material_expressions(uv,'',mask,'UV')
    assert edit.connect_material_expressions(fade,'',mask,'Fade')
    assert edit.connect_material_expressions(age,'',mask,'Age')
    assert edit.connect_material_property(tint,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    assert edit.connect_material_property(mask,'',unreal.MaterialProperty.MP_OPACITY)
    edit.recompile_material(m)
    assert unreal.EditorAssetLibrary.save_loaded_asset(m)
for node in edit.get_material_expressions(m):
    if isinstance(node,unreal.MaterialExpressionCustom):
        old=node.get_editor_property('code')
        new=old.replace('.65+.2*sin(UV.y*21+UV.x*9+Age*3)+.15*sin(UV.y*37-UV.x*17+Age*5)', '.85+.08*sin(UV.y*21+UV.x*9+Age*3)+.07*sin(UV.y*37-UV.x*17+Age*5)')
        if old!=new:
            node.set_editor_property('code',new);edit.recompile_material(m);assert unreal.EditorAssetLibrary.save_loaded_asset(m)
spark=unreal.load_asset(dest+'/M_HealingSpark')
if spark is None:
    spark=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_HealingSpark',dest,unreal.Material,unreal.MaterialFactoryNew())
    spark.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
    spark.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    spark.set_editor_property('two_sided',True);spark.set_editor_property('used_with_instanced_static_meshes',True)
    uv=edit.create_material_expression(spark,unreal.MaterialExpressionTextureCoordinate,-600,0)
    tint=edit.create_material_expression(spark,unreal.MaterialExpressionVectorParameter,-600,150)
    tint.set_editor_property('parameter_name','Tint');tint.set_editor_property('default_value',unreal.LinearColor(.6,1.5,.4,1))
    fade=edit.create_material_expression(spark,unreal.MaterialExpressionScalarParameter,-600,300)
    fade.set_editor_property('parameter_name','Fade');fade.set_editor_property('default_value',.8)
    mask=edit.create_material_expression(spark,unreal.MaterialExpressionCustom,-250,0)
    mask.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    pins=[]
    for name in ['UV','Fade']:
        p=unreal.CustomInput();p.set_editor_property('input_name',name);pins.append(p)
    mask.set_editor_property('inputs',pins)
    mask.set_editor_property('code','''float2 p=abs(UV*2-1);
float center=exp(-dot(p,p)*8);
float points=pow(saturate(1-p.x),18)*pow(saturate(1-p.y),2)+pow(saturate(1-p.y),18)*pow(saturate(1-p.x),2);
return saturate(center*.5+points*.8)*Fade;''')
    assert edit.connect_material_expressions(uv,'',mask,'UV')
    assert edit.connect_material_expressions(fade,'',mask,'Fade')
    assert edit.connect_material_property(tint,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    assert edit.connect_material_property(mask,'',unreal.MaterialProperty.MP_OPACITY)
    edit.recompile_material(spark);assert unreal.EditorAssetLibrary.save_loaded_asset(spark)
unreal.log('[CelestHealing] Healing draft materials ready')
