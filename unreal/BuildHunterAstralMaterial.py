import unreal
name='M_HunterAstralPrototype'
path='/Game/Combat/Materials'
tools=unreal.AssetToolsHelpers.get_asset_tools()
edit=unreal.MaterialEditingLibrary
material=unreal.load_asset(path+'/'+name)
if material is None:
    material=tools.create_asset(name,path,unreal.Material,unreal.MaterialFactoryNew())
    material.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property('two_sided',True)
    material.set_editor_property('enable_responsive_aa',True)
    color=edit.create_material_expression(material,unreal.MaterialExpressionConstant3Vector,-300,-100)
    color.set_editor_property('constant',unreal.LinearColor(.18,.65,1,1))
    alpha=edit.create_material_expression(material,unreal.MaterialExpressionConstant,-300,100)
    alpha.set_editor_property('r',.24)
    edit.connect_material_property(color,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.connect_material_property(alpha,'',unreal.MaterialProperty.MP_OPACITY)
    edit.set_material_usage(material,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    edit.recompile_material(material)
    if not unreal.EditorAssetLibrary.save_loaded_asset(material):raise RuntimeError('Astral material save failed')
unreal.log('[CelestHunter] Astral prototype material ready')
