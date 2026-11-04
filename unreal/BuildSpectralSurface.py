"""Shape-independent spectral surface for future creatures, weapons and projectiles.

This creates a material prototype only; it does not replace character materials.
"""
import unreal
DEST='/Game/Combat/VFX/Souls'
edit=unreal.MaterialEditingLibrary
tools=unreal.AssetToolsHelpers.get_asset_tools()
path=DEST+'/M_SpectralSurface'
m=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
if m is None:
    m=tools.create_asset('M_SpectralSurface',DEST,unreal.Material,unreal.MaterialFactoryNew())
    m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('two_sided',True)
    m.set_editor_property('enable_responsive_aa',True)
    edit.set_material_usage(m,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    m.set_editor_property('used_with_instanced_static_meshes',True)
    pins=[]
    for key,value in [('Tint',(.015,.8,.46,1)),('CoreTint',(.48,1,.86,1))]:
        node=edit.create_material_expression(m,unreal.MaterialExpressionVectorParameter,-900,len(pins)*100)
        node.set_editor_property('parameter_name',key);node.set_editor_property('default_value',unreal.LinearColor(*value))
        pins.append((key,node,'RGB'))
    for key,value in [('Brightness',2.2),('Opacity',.55),('FlowSpeed',.65)]:
        node=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-900,len(pins)*100)
        node.set_editor_property('parameter_name',key);node.set_editor_property('default_value',value)
        pins.append((key,node,''))
    for key,cls,output in [('Position',unreal.MaterialExpressionWorldPosition,''),('Clock',unreal.MaterialExpressionTime,''),('Rim',unreal.MaterialExpressionFresnel,'')]:
        node=edit.create_material_expression(m,cls,-900,len(pins)*100);pins.append((key,node,output))
    custom=edit.create_material_expression(m,unreal.MaterialExpressionCustom,-300,0)
    custom.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    inputs=[]
    for key,node,output in pins:
        pin=unreal.CustomInput();pin.set_editor_property('input_name',key);inputs.append(pin)
    custom.set_editor_property('inputs',inputs)
    custom.set_editor_property('code','''
float t=Clock*FlowSpeed;
float flow=.5+.5*sin(Position.z*.07-t+sin(Position.x*.045+t*.3)*1.8+sin(Position.y*.06-t*.5));
float highlight=saturate(Rim*.8+pow(flow,5)*.18);
float3 color=lerp(Tint,CoreTint,highlight);
return float4(color*Brightness*(.35+highlight*.65),saturate(Opacity*(.65+flow*.15+Rim*.2)));
''')
    for key,node,output in pins:assert edit.connect_material_expressions(node,output,custom,key)
    for alpha,prop,y in [(False,unreal.MaterialProperty.MP_EMISSIVE_COLOR,0),(True,unreal.MaterialProperty.MP_OPACITY,180)]:
        mask=edit.create_material_expression(m,unreal.MaterialExpressionComponentMask,0,y)
        for key,value in [('r',not alpha),('g',not alpha),('b',not alpha),('a',alpha)]:mask.set_editor_property(key,value)
        assert edit.connect_material_expressions(custom,'',mask,'')
        assert edit.connect_material_property(mask,'',prop)
    edit.recompile_material(m)
    if not unreal.EditorAssetLibrary.save_loaded_asset(m):raise RuntimeError('Cannot save spectral surface')
name='MI_SpectralSurface_Turquoise'
if not unreal.EditorAssetLibrary.does_asset_exist(DEST+'/'+name):
    instance=tools.create_asset(name,DEST,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
    edit.set_material_instance_parent(instance,m);edit.update_material_instance(instance)
    if not unreal.EditorAssetLibrary.save_loaded_asset(instance):raise RuntimeError('Cannot save spectral instance')
unreal.log('SPECTRAL_SURFACE_READY '+DEST)
