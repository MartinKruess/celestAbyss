"""Author shared swirling comet materials; class palettes are applied at runtime.

Geometry/motion live in CelestMagicProjectile; no animation or air material changes.
"""
import unreal
if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
    raise RuntimeError('Stop PIE before authoring comet materials.')
edit=unreal.MaterialEditingLibrary

def create(suffix,additive,code,opacity):
    name='M_AutoAttackComet'+suffix
    path='/Game/Combat/Materials/'+name
    material=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if material is None:
        material=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,'/Game/Combat/Materials',unreal.Material,unreal.MaterialFactoryNew())
    else:
        unreal.log('[CelestComet] Existing master preserved: '+path)
        return
    material.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE if additive else unreal.BlendMode.BLEND_OPAQUE)
    material.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property('two_sided',suffix=='Tail')
    if additive:material.set_editor_property('enable_responsive_aa',True)
    def node(cls,x,y):return edit.create_material_expression(material,cls,x,y)
    uv=node(unreal.MaterialExpressionTextureCoordinate,-800,-150)
    clock=node(unreal.MaterialExpressionTime,-800,0)
    rim=node(unreal.MaterialExpressionFresnel,-800,160)
    rim.set_editor_property('exponent',2.)
    rim.set_editor_property('base_reflect_fraction',0.)
    color=node(unreal.MaterialExpressionVectorParameter,-800,340)
    color.set_editor_property('parameter_name','EnergyColor')
    color.set_editor_property('default_value',unreal.LinearColor(.018,.22,.003,1))
    hot_color=node(unreal.MaterialExpressionVectorParameter,-800,500)
    hot_color.set_editor_property('parameter_name','HotColor')
    hot_color.set_editor_property('default_value',unreal.LinearColor(.7,1.25,.045,1))
    def custom(source,out_type,x,y):
        expression=node(unreal.MaterialExpressionCustom,x,y)
        expression.set_editor_property('output_type',out_type)
        inputs=[]
        for key in ['UV','Clock','Rim','Tint','HotTint']:
            item=unreal.CustomInput();item.set_editor_property('input_name',key);inputs.append(item)
        expression.set_editor_property('inputs',inputs)
        expression.set_editor_property('code',source)
        for origin,output,pin in [(uv,'','UV'),(clock,'','Clock'),(rim,'','Rim'),(color,'RGB','Tint'),(hot_color,'RGB','HotTint')]:
            if not edit.connect_material_expressions(origin,output,expression,pin):raise RuntimeError('Failed to connect '+pin)
        return expression
    light=custom(code,unreal.CustomMaterialOutputType.CMOT_FLOAT3,-350,-100)
    if not edit.connect_material_property(light,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR):raise RuntimeError('No emissive connection')
    if additive:
        alpha=custom(opacity,unreal.CustomMaterialOutputType.CMOT_FLOAT1,-350,270)
        if not edit.connect_material_property(alpha,'',unreal.MaterialProperty.MP_OPACITY):raise RuntimeError('No opacity connection')
    errors=edit.recompile_material(material)
    if errors:raise RuntimeError(name+': '+str(errors))
    if not unreal.EditorAssetLibrary.save_loaded_asset(material):raise RuntimeError('Cannot save '+name)
    unreal.log('[CelestComet] Material compiled and saved: '+path)

create('Core',False,'''
float u=UV.x*6.2831853+Clock*.5,v=UV.y*3.14159265,t=Clock*2.8;
float3 q=float3(cos(u)*sin(v),sin(u)*sin(v),cos(v));
float warp=sin(dot(q,float3(8,5,11))+t)+.5*sin(dot(q,float3(17,-13,7))-t*.6);
float flow=dot(q,float3(10,14,8))+warp*2.4-t;
float vein=pow(saturate(.5+.5*sin(flow)),9.);
float threads=pow(saturate(.5+.5*sin(flow*2.7+warp)),16.);
float body=.5+.5*sin(dot(q,float3(19,11,-7))+warp);
float center=pow(saturate(1-Rim),2.)*.13;
return Tint*(.35+body*1.3)+HotTint*(vein*3.2+threads*1.1+center);
''','')

create('Glow',True,'''
float wave=.65+.35*sin(UV.x*31.4159+UV.y*18.8496-Clock*6);
return (Tint*.4+HotTint*(.15+Rim*.9))*wave;
''','''
float wave=.65+.35*sin(UV.x*31.4159+UV.y*18.8496-Clock*6);
return saturate((.08+Rim*.3)*wave);
''')

create('Tail',True,'''
float t=Clock*11;
float flame=.5+.5*sin(UV.x*31.4159+UV.y*20-t+sin(UV.y*13+t*.4));
float fade=pow(saturate(1-UV.y),.65);
return (Tint*(.5+flame)+HotTint*flame*2.2)*fade;
''','''
float flame=.5+.5*sin(UV.x*31.4159+UV.y*20-Clock*11+sin(UV.y*13+Clock*4.4));
return saturate(pow(saturate(1-UV.y),.8)*(.3+flame*.55));
''')

# Editable per-class presets, separate from the shared graphs.
palettes={
    'Herbalist':((.018,.22,.003),(.7,1.25,.045)),
    'Ritualist':((.004,.006,.012),(.055,.065,.085)),
    'Luminet':((.12,.07,.55),(.20,.11,.50)),
    'Healer':((.015,.22,.65),(.08,.26,.48)),
}
for class_name,(body,hot) in palettes.items():
    for part in ['Core','Glow','Tail']:
        name='MI_AutoAttack_'+class_name+'_'+part
        folder='/Game/Combat/Materials/AutoAttacks'
        instance=unreal.load_asset(folder+'/'+name) if unreal.EditorAssetLibrary.does_asset_exist(folder+'/'+name) else None
        if instance is None:
            instance=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
            edit.set_material_instance_parent(instance,unreal.load_asset('/Game/Combat/Materials/M_AutoAttackComet'+part))
            edit.set_material_instance_vector_parameter_value(instance,'EnergyColor',unreal.LinearColor(*body,1))
            edit.set_material_instance_vector_parameter_value(instance,'HotColor',unreal.LinearColor(*hot,1))
            if not unreal.EditorAssetLibrary.save_loaded_asset(instance):raise RuntimeError('Cannot save '+name)
        unreal.log('[CelestComet] Editable class preset ready: '+folder+'/'+name)
