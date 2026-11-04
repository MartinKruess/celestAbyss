"""Additive torso overlay; original skin, clothes and armour remain underneath."""
import unreal
DEST='/Game/Combat/VFX/Souls'
edit=unreal.MaterialEditingLibrary
path=DEST+'/M_SoulReservoirGlow'
if not unreal.EditorAssetLibrary.does_asset_exist(path):
    m=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_SoulReservoirGlow',DEST,unreal.Material,unreal.MaterialFactoryNew())
    m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
    m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('enable_responsive_aa',True)
    edit.set_material_usage(m,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    pins=[]
    for key,cls in [('Position',unreal.MaterialExpressionWorldPosition),('Clock',unreal.MaterialExpressionTime),('Rim',unreal.MaterialExpressionFresnel)]:
        pins.append((key,edit.create_material_expression(m,cls,-900,len(pins)*100),''))
    for key,value in [('Glow',0.),('Brightness',3.)]:
        n=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-900,len(pins)*100)
        n.set_editor_property('parameter_name',key);n.set_editor_property('default_value',value);pins.append((key,n,''))
    for key,value in [('Tint',(.015,.8,.46,1)),('Origin',(0,0,0,1))]:
        n=edit.create_material_expression(m,unreal.MaterialExpressionVectorParameter,-900,len(pins)*100)
        n.set_editor_property('parameter_name',key);n.set_editor_property('default_value',unreal.LinearColor(*value));pins.append((key,n,'RGB'))
    shader=edit.create_material_expression(m,unreal.MaterialExpressionCustom,-300,0)
    shader.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    inputs=[]
    for key,n,out in pins:
        p=unreal.CustomInput();p.set_editor_property('input_name',key);inputs.append(p)
    shader.set_editor_property('inputs',inputs)
    shader.set_editor_property('code','''
float3 p=Position-Origin;
float torso=exp(-pow((p.z-110)/34,2))*exp(-dot(p.xy,p.xy)/1300);
float core=exp(-pow((p.z-112)/18,2))*exp(-dot(p.xy,p.xy)/650);
float flow=.5+.5*sin(p.z*.12-Clock*.8+sin(p.y*.13+Clock*.4)*1.4);
float density=torso*(.16+flow*.13+Rim*.10)+core*.18;
return float4(Tint*Brightness,saturate(Glow*density));
''')
    for key,n,out in pins:assert edit.connect_material_expressions(n,out,shader,key)
    for alpha,prop,y in [(False,unreal.MaterialProperty.MP_EMISSIVE_COLOR,0),(True,unreal.MaterialProperty.MP_OPACITY,180)]:
        mask=edit.create_material_expression(m,unreal.MaterialExpressionComponentMask,0,y)
        for key,value in [('r',not alpha),('g',not alpha),('b',not alpha),('a',alpha)]:mask.set_editor_property(key,value)
        assert edit.connect_material_expressions(shader,'',mask,'');assert edit.connect_material_property(mask,'',prop)
    edit.recompile_material(m)
    if not unreal.EditorAssetLibrary.save_loaded_asset(m):raise RuntimeError('Reservoir material save failed')
unreal.log('SOUL_RESERVOIR_MATERIAL_READY')
