"""Give the existing new filament master a soft view-facing cross section."""
import unreal
m=unreal.load_asset('/Game/Combat/Projectiles/Arrow/SkillEffects/M_ArrowFilament')
if not m:raise RuntimeError('Missing filament master')
if unreal.EditorAssetLibrary.get_metadata_tag(m,'Celest.SoftFilament')=='1':raise RuntimeError('Already softened')
edit=unreal.MaterialEditingLibrary
opacity=next(n for n in unreal.ObjectIterator(unreal.MaterialExpressionScalarParameter) if n.get_outer()==m and str(n.get_editor_property('parameter_name'))=='Opacity')
rim=edit.create_material_expression(m,unreal.MaterialExpressionFresnel,-400,300)
rim.set_editor_property('exponent',1.);rim.set_editor_property('base_reflect_fraction',0.)
inverse=edit.create_material_expression(m,unreal.MaterialExpressionOneMinus,-200,300)
multiply=edit.create_material_expression(m,unreal.MaterialExpressionMultiply,0,200)
for source,target,pin in [(rim,inverse,''),(inverse,multiply,'A'),(opacity,multiply,'B')]:
    if not edit.connect_material_expressions(source,'',target,pin):raise RuntimeError('Failed filament soft edge')
edit.connect_material_property(multiply,'',unreal.MaterialProperty.MP_OPACITY)
edit.recompile_material(m)
unreal.EditorAssetLibrary.set_metadata_tag(m,'Celest.SoftFilament','1')
unreal.EditorAssetLibrary.save_loaded_asset(m)
unreal.log('[CelestArrowStyles] Soft filament edge compiled')
