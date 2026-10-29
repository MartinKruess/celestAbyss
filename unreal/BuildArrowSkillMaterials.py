"""Shared instanced luminous filament material; palettes are runtime parameters."""
import unreal
dest='/Game/Combat/Projectiles/Arrow/SkillEffects'
name='M_ArrowFilament'
if unreal.EditorAssetLibrary.does_asset_exist(dest+'/'+name):
    raise RuntimeError('Preserving existing filament master')
edit=unreal.MaterialEditingLibrary
m=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,dest,unreal.Material,unreal.MaterialFactoryNew())
m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('enable_responsive_aa',True)
m.set_editor_property('used_with_instanced_static_meshes',True)
tint=edit.create_material_expression(m,unreal.MaterialExpressionVectorParameter,-400,-100)
tint.set_editor_property('parameter_name','Tint');tint.set_editor_property('default_value',unreal.LinearColor(2,1.5,.5,1))
opacity=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-400,100)
opacity.set_editor_property('parameter_name','Opacity');opacity.set_editor_property('default_value',.9)
if not edit.connect_material_property(tint,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR):raise RuntimeError('No filament color')
if not edit.connect_material_property(opacity,'',unreal.MaterialProperty.MP_OPACITY):raise RuntimeError('No filament alpha')
edit.recompile_material(m)
if not unreal.EditorAssetLibrary.save_loaded_asset(m):raise RuntimeError('Save failed')
unreal.log('[CelestArrowStyles] Instanced filament material ready')
