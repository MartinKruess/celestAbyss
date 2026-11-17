"""Create reusable soul material and instances; preserve existing graphs on rerun."""
from pathlib import Path
import json
import unreal

ROOT=Path(__file__).resolve().parents[1]
shader=(ROOT/'unreal/VFX/SoulEnergy.hlsl').read_text().replace('__SOUL_GLYPHS__',(ROOT/'unreal/VFX/SoulMarkerGlyphs.hlsl').read_text())
DEST='/Game/Combat/VFX/Souls'
edit=unreal.MaterialEditingLibrary
tools=unreal.AssetToolsHelpers.get_asset_tools()
if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
    raise RuntimeError('Stop PIE before material authoring')
path=DEST+'/M_SoulEnergy'
m=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
if m is None:
    m=tools.create_asset('M_SoulEnergy',DEST,unreal.Material,unreal.MaterialFactoryNew())
    m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
    m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('two_sided',True)
    m.set_editor_property('enable_responsive_aa',True)
    m.set_editor_property('used_with_instanced_static_meshes',True)
    pins=[]
    for key,cls in [('UV',unreal.MaterialExpressionTextureCoordinate),('Clock',unreal.MaterialExpressionTime)]:
        pins.append((key,edit.create_material_expression(m,cls,-900,len(pins)*100),''))
    for key,value in [('FlowSpeed',.65),('Brightness',2.2),('Opacity',.8),('Seed',0),('Marker',0)]:
        node=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-900,len(pins)*100)
        node.set_editor_property('parameter_name',key);node.set_editor_property('default_value',value)
        pins.append((key,node,''))
    for key,value in [('Tint',(.015,.8,.46,1)),('CoreTint',(.48,1,.86,1))]:
        node=edit.create_material_expression(m,unreal.MaterialExpressionVectorParameter,-900,len(pins)*100)
        node.set_editor_property('parameter_name',key);node.set_editor_property('default_value',unreal.LinearColor(*value))
        pins.append((key,node,'RGB'))
    custom=edit.create_material_expression(m,unreal.MaterialExpressionCustom,-400,0)
    custom.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    inputs=[]
    for key,node,output in pins:
        pin=unreal.CustomInput();pin.set_editor_property('input_name',key);inputs.append(pin)
    custom.set_editor_property('inputs',inputs)
    custom.set_editor_property('code',shader)
    for key,node,output in pins:
        if not edit.connect_material_expressions(node,output,custom,key):raise RuntimeError(key)
    for alpha,prop,y in [(False,unreal.MaterialProperty.MP_EMISSIVE_COLOR,0),(True,unreal.MaterialProperty.MP_OPACITY,200)]:
        mask=edit.create_material_expression(m,unreal.MaterialExpressionComponentMask,0,y)
        for k,v in [('r',not alpha),('g',not alpha),('b',not alpha),('a',alpha)]:mask.set_editor_property(k,v)
        assert edit.connect_material_expressions(custom,'',mask,'')
        assert edit.connect_material_property(mask,'',prop)
customs=[n for n in unreal.ObjectIterator(unreal.MaterialExpressionCustom) if n.get_outer()==m]
if len(customs)!=1:raise RuntimeError('Unexpected soul graph; preserving it')
customs[0].set_editor_property('code',shader)
edit.recompile_material(m)
if not unreal.EditorAssetLibrary.save_loaded_asset(m):raise RuntimeError('Master save failed')
for name,marker in [('MI_SoulEnergy_Turquoise',0),('MI_SoulMarker_Turquoise',1)]:
    path=DEST+'/'+name
    instance=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if instance is None:
        instance=tools.create_asset(name,DEST,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
        edit.set_material_instance_parent(instance,m)
        edit.set_material_instance_scalar_parameter_value(instance,'Marker',marker)
        edit.update_material_instance(instance)
        if not unreal.EditorAssetLibrary.save_loaded_asset(instance):raise RuntimeError('Instance save failed')
(ROOT/'tmp/soul-material-build.json').write_text(json.dumps({'master':m.get_path_name(),'instances':['MI_SoulEnergy_Turquoise','MI_SoulMarker_Turquoise'],'gameplayIntegrated':False},indent=2))
unreal.log('SOUL_MATERIAL_READY '+DEST)
