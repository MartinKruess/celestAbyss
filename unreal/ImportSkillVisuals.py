"""Import the supplied placeholder icons and build a procedural UI glow material."""
from pathlib import Path
import unreal

source = Path(__file__).resolve().parent / 'UI' / 'Icons' / 'Skills'
if not source.is_dir():
    source = Path(__file__).resolve().parent.parent / 'ThirdParty' / 'UI' / 'Icons' / 'Skills'
for filename, name in [('skill_p.png', 'T_SkillPhysical'), ('skill_m.png', 'T_SkillMagical')]:
    task = unreal.AssetImportTask()
    task.filename = str(source / filename)
    task.destination_path = '/Game/UI/Icons/Skills'
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(task.destination_path + '/' + name)
    if not isinstance(texture, unreal.Texture2D):
        raise RuntimeError('Skill icon import failed: ' + filename)
    texture.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('max_texture_size', 512)
    texture.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    unreal.EditorAssetLibrary.save_loaded_asset(texture)

path = '/Game/UI/Materials/M_UI_SkillGlow'
material = unreal.load_asset(path)
if material is None:
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_UI_SkillGlow', '/Game/UI/Materials', unreal.Material, unreal.MaterialFactoryNew())
material.set_editor_property('material_domain', unreal.MaterialDomain.MD_UI)
material.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
edit = unreal.MaterialEditingLibrary
edit.delete_all_material_expressions(material)
uv = edit.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -650, -200)
clock = edit.create_material_expression(material, unreal.MaterialExpressionTime, -650, -80)
tint = edit.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -650, 60)
tint.set_editor_property('parameter_name', 'Tint')
tint.set_editor_property('default_value', unreal.LinearColor(0.95, 0.62, 0.22, 1))
strength = edit.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -650, 180)
strength.set_editor_property('parameter_name', 'Strength')
strength.set_editor_property('default_value', 0.4)
custom = edit.create_material_expression(material, unreal.MaterialExpressionCustom, -250, -100)
custom.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT4)
inputs = []
for name in ['UV', 'Clock', 'Tint', 'Strength']:
    entry = unreal.CustomInput()
    entry.set_editor_property('input_name', name)
    inputs.append(entry)
custom.set_editor_property('inputs', inputs)
custom.set_editor_property('code', '''
float2 p = abs(UV * 2.0 - 1.0);
float edge = abs(max(p.x, p.y) - 0.70);
float rim = 1.0 - smoothstep(0.012, 0.038, edge);
float halo = exp(-edge * 17.0) * 0.42;
float angle = atan2(UV.y-0.5, UV.x-0.5);
float flow = pow(saturate(0.5 + 0.5 * sin(angle * 3.0 - Clock * 2.0)), 7.0);
float pulse = 0.8 + 0.2 * sin(Clock * 2.3);
return float4(Tint.rgb * (0.85 + flow * 0.5), saturate((rim + halo) * Strength * pulse));
''')
for node, output, name in [(uv, '', 'UV'), (clock, '', 'Clock'), (tint, '', 'Tint'), (strength, '', 'Strength')]:
    if not edit.connect_material_expressions(node, output, custom, name):
        raise RuntimeError('Material connection failed: ' + name)
alpha = edit.create_material_expression(material, unreal.MaterialExpressionComponentMask, 10, 150)
for channel in ['r', 'g', 'b']:
    alpha.set_editor_property(channel, False)
alpha.set_editor_property('a', True)
edit.connect_material_expressions(custom, '', alpha, '')
edit.connect_material_property(custom, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
edit.connect_material_property(alpha, '', unreal.MaterialProperty.MP_OPACITY)
edit.recompile_material(material)
unreal.EditorAssetLibrary.save_loaded_asset(material)
unreal.log('[CelestSkills] Imported both skill icons and saved the UI glow material.')
