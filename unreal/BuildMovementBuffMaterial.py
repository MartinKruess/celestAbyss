"""Build the shared movement material, including source-relative soft clipping."""
import unreal
DEST='/Game/Combat/SelfBuffs/Drafts'
material=unreal.load_asset(DEST+'/M_MovementBuffMoteSoft')
if not material:
    material=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_MovementBuffMoteSoft',DEST,unreal.Material,unreal.MaterialFactoryNew())
edit=unreal.MaterialEditingLibrary
expressions=edit.get_material_expressions(material)
def expression(cls,x,y,parameter=None):
    for node in expressions:
        if isinstance(node,cls) and (parameter is None or str(node.get_editor_property('parameter_name'))==parameter):
            return node
    return edit.create_material_expression(material,cls,x,y)
material.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
material.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property('two_sided',True)
material.set_editor_property('used_with_instanced_static_meshes',True)
uv=expression(unreal.MaterialExpressionTextureCoordinate,-600,0)
tint=expression(unreal.MaterialExpressionVectorParameter,-600,150,'Tint')
tint.set_editor_property('parameter_name','Tint')
tint.set_editor_property('default_value',unreal.LinearColor(3.5,2.,.22,1))
opacity=expression(unreal.MaterialExpressionScalarParameter,-600,300,'Opacity')
opacity.set_editor_property('parameter_name','Opacity')
opacity.set_editor_property('default_value',.72)
position=expression(unreal.MaterialExpressionWorldPosition,-600,450)
origin=expression(unreal.MaterialExpressionVectorParameter,-600,600,'EffectOrigin')
origin.set_editor_property('parameter_name','EffectOrigin')
origin.set_editor_property('default_value',unreal.LinearColor(0,0,0,1))
right=expression(unreal.MaterialExpressionVectorParameter,-600,750,'EffectRight')
right.set_editor_property('parameter_name','EffectRight')
right.set_editor_property('default_value',unreal.LinearColor(1,0,0,1))
forward=expression(unreal.MaterialExpressionVectorParameter,-600,900,'EffectForward')
forward.set_editor_property('parameter_name','EffectForward')
forward.set_editor_property('default_value',unreal.LinearColor(0,1,0,1))
scale=expression(unreal.MaterialExpressionScalarParameter,-600,1050,'EffectScale')
scale.set_editor_property('parameter_name','EffectScale')
scale.set_editor_property('default_value',1.)
shape=expression(unreal.MaterialExpressionCustom,-200,0)
shape.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT1)
pins=[]
for key in ('UV','Opacity','Position','Origin','Right','Forward','Scale'):
    pin=unreal.CustomInput();pin.set_editor_property('input_name',key);pins.append(pin)
shape.set_editor_property('inputs',pins)
shape.set_editor_property('code',"""float2 p=(UV-.5)*2;
float width=.16*pow(saturate(1-abs(p.y)),.8);
float center=saturate(1-abs(p.x)/max(.001,width));
float halo=exp(-p.x*p.x*85)*pow(saturate(1-abs(p.y)),2)*.2;
float3 offset=(Position-Origin)/max(.001,Scale);
float radius=length(float2(dot(offset,Right),dot(offset,Forward)));
float limit=201-61*pow(saturate(radius/44),1.6);
float envelope=1-smoothstep(limit-5,limit+1.5,offset.z);
return saturate(pow(center,1.6)*pow(saturate(1-abs(p.y)),.5)+halo)*Opacity*envelope;""")
for key,node in [('UV',uv),('Opacity',opacity),('Position',position),('Origin',origin),('Right',right),('Forward',forward),('Scale',scale)]:
    output='RGB' if key in ('Origin','Right','Forward') else ''
    if not edit.connect_material_expressions(node,output,shape,key):raise RuntimeError('Missing material input '+key)
edit.connect_material_property(shape,'',unreal.MaterialProperty.MP_OPACITY)
edit.connect_material_property(tint,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
edit.recompile_material(material)
unreal.EditorAssetLibrary.save_loaded_asset(material,False)

unreal.log('[CelestMovementBuff] Runtime movement material saved.')
