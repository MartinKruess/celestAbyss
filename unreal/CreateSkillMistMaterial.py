"""Create the restrained procedural UI material for the skill-tree background."""
from pathlib import Path
import unreal
path='/Game/UI/Materials/M_UI_SkillMist'
material=unreal.load_asset(path)
if material is None:
    material=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_UI_SkillMist','/Game/UI/Materials',unreal.Material,unreal.MaterialFactoryNew())
if material is None:
    raise RuntimeError('Could not create skill mist material')
material.set_editor_property('material_domain',unreal.MaterialDomain.MD_UI)
material.set_editor_property('blend_mode',unreal.BlendMode.BLEND_OPAQUE)
edit=unreal.MaterialEditingLibrary
edit.delete_all_material_expressions(material)
uv=edit.create_material_expression(material,unreal.MaterialExpressionTextureCoordinate,-600,-120)
clock=edit.create_material_expression(material,unreal.MaterialExpressionTime,-600,20)
clock.set_editor_property('ignore_pause',True)
viewport=edit.create_material_expression(material,unreal.MaterialExpressionVectorParameter,-600,160)
viewport.set_editor_property('parameter_name','Viewport')
viewport.set_editor_property('default_value',unreal.LinearColor(1600,900,0,0))
custom=edit.create_material_expression(material,unreal.MaterialExpressionCustom,-180,-120)
custom.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT3)
inputs=[]
for name in ['UV','Clock','Viewport']:
    entry=unreal.CustomInput();entry.set_editor_property('input_name',name);inputs.append(entry)
custom.set_editor_property('inputs',inputs)
custom.set_editor_property('code',(Path(__file__).parent/'UI/Materials/SkillMist.hlsl').read_text(encoding='utf-8-sig'))
for node,output,name in [(uv,'','UV'),(clock,'','Clock'),(viewport,'RGBA','Viewport')]:
    if not edit.connect_material_expressions(node,output,custom,name):
        raise RuntimeError('Failed to connect '+name)
if not edit.connect_material_property(custom,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR):
    raise RuntimeError('Failed to connect final UI color')
errors=edit.recompile_material(material)
if errors:
    raise RuntimeError('Material compile errors: '+str(errors))
if not unreal.EditorAssetLibrary.save_loaded_asset(material):
    raise RuntimeError("UI material was not saved; run outside play mode")
unreal.log('[CelestSkillMist] UI material compiled and saved: '+path)
