"""Visibility revision of the existing air material; preserve its graph and animations."""
import unreal
if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
    raise RuntimeError('Stop PIE before adjusting the saved material.')
material=unreal.load_asset('/Game/Combat/Materials/M_AutoAttackAir')
if material is None:
    raise RuntimeError('Install the original air material first.')
edit=unreal.MaterialEditingLibrary
expressions=edit.get_material_expressions(material)
values={'WobbleStrength':.3,'RimOpacity':.5,'CoreOpacity':.05}
found=set()
for expression in expressions:
    if isinstance(expression,unreal.MaterialExpressionScalarParameter):
        name=str(expression.get_editor_property('parameter_name'))
        if name in values:
            expression.set_editor_property('default_value',values[name]);found.add(name)
    elif isinstance(expression,unreal.MaterialExpressionVectorParameter):
        if str(expression.get_editor_property('parameter_name'))=='RimColor':
            expression.set_editor_property('default_value',unreal.LinearColor(1.6,1.9,2.,1))
    elif isinstance(expression,unreal.MaterialExpressionFresnel):
        expression.set_editor_property('exponent',2.2)
if found!=set(values):
    raise RuntimeError('Expected material parameters missing: '+str(set(values)-found))
shell=next((e for e in expressions if isinstance(e,unreal.MaterialExpressionScalarParameter) and str(e.get_editor_property('parameter_name'))=='ShellExpansionCm'),None)
if shell is None:
    normal=edit.create_material_expression(material,unreal.MaterialExpressionVertexNormalWS,-600,1040)
    expansion=edit.create_material_expression(material,unreal.MaterialExpressionMultiply,-100,1040)
    shell=edit.create_material_expression(material,unreal.MaterialExpressionScalarParameter,-600,1180)
    shell.set_editor_property('parameter_name','ShellExpansionCm')
    if not (edit.connect_material_expressions(normal,'',expansion,'A') and edit.connect_material_expressions(shell,'',expansion,'B') and edit.connect_material_property(expansion,'',unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)):
        raise RuntimeError('Could not connect the visual shell.')
shell.set_editor_property('default_value',.4)
errors=edit.recompile_material(material)
if errors:raise RuntimeError('Air material compile errors: '+str(errors))
if not unreal.EditorAssetLibrary.save_loaded_asset(material):raise RuntimeError('Could not save updated air material')
unreal.log('[CelestAirCheck] Visibility revision saved: broader brighter rim, stronger refraction normals, 4cm visual diameter. No native build needed.')
