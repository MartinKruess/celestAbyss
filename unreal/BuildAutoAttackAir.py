"""Author the small refractive auto-attack orb, independently of accepted animations."""
import unreal

if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
    raise RuntimeError('Stop PIE before authoring the auto-attack material.')

path = '/Game/Combat/Materials/M_AutoAttackAir'
material = unreal.load_asset(path)
if material is None:
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        'M_AutoAttackAir', '/Game/Combat/Materials', unreal.Material, unreal.MaterialFactoryNew())
if material is None:
    raise RuntimeError('Could not create auto-attack material')

material.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
material.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property('refraction_method', unreal.RefractionMode.RM_INDEX_OF_REFRACTION)
material.set_editor_property('two_sided', False)
edit = unreal.MaterialEditingLibrary
edit.delete_all_material_expressions(material)

def node(kind, x, y):
    return edit.create_material_expression(material, kind, x, y)

def scalar(name, value, x, y):
    result = node(unreal.MaterialExpressionScalarParameter, x, y)
    result.set_editor_property('parameter_name', name)
    result.set_editor_property('default_value', value)
    return result

def connect(source, output, target, pin):
    if not edit.connect_material_expressions(source, output, target, pin):
        raise RuntimeError('Could not connect '+pin)

def output(source, prop):
    if not edit.connect_material_property(source, '', prop):
        raise RuntimeError('Could not connect material output '+str(prop))

uv = node(unreal.MaterialExpressionTextureCoordinate, -900, 0)
clock = node(unreal.MaterialExpressionTime, -900, 140)
strength = scalar('WobbleStrength', .3, -900, 280)
normal = node(unreal.MaterialExpressionCustom, -600, 0)
normal.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
inputs = []
for name in ['UV', 'Clock', 'Strength']:
    item = unreal.CustomInput()
    item.set_editor_property('input_name', name)
    inputs.append(item)
normal.set_editor_property('inputs', inputs)
# Periodic longitude keeps the sphere's UV seam continuous. No external textures.
normal.set_editor_property('code', '''
float u=UV.x*6.2831853, v=UV.y*6.2831853, t=Clock*1.8;
float pole=sin(UV.y*3.14159265);
float x=sin(u*3+t+sin(v*2-t*.6))*.65+sin(u*7-v*3-t*.8)*.35;
float y=cos(u*4-v*3-t*.7)*.65+sin(u*2+v*5+t*.9)*.35;
return normalize(float3(x*Strength*pole,y*Strength*pole,1));
''')
connect(uv, '', normal, 'UV')
connect(clock, '', normal, 'Clock')
connect(strength, '', normal, 'Strength')
output(normal, unreal.MaterialProperty.MP_NORMAL)

rim = node(unreal.MaterialExpressionFresnel, -600, 420)
rim.set_editor_property('exponent', 2.2)
rim.set_editor_property('base_reflect_fraction', 0.)
opacity = node(unreal.MaterialExpressionMultiply, -300, 220)
connect(rim, '', opacity, 'A')
connect(scalar('RimOpacity', .5, -600, 600), '', opacity, 'B')
base = node(unreal.MaterialExpressionAdd, -100, 220)
connect(opacity, '', base, 'A')
connect(scalar('CoreOpacity', .05, -300, 700), '', base, 'B')
output(base, unreal.MaterialProperty.MP_OPACITY)

tint = node(unreal.MaterialExpressionVectorParameter, -600, 820)
tint.set_editor_property('parameter_name', 'RimColor')
tint.set_editor_property('default_value', unreal.LinearColor(1.6, 1.9, 2., 1))
light = node(unreal.MaterialExpressionMultiply, -100, 480)
connect(tint, 'RGB', light, 'A')
connect(rim, '', light, 'B')
output(light, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
output(scalar('RefractionIndex', 1.025, -100, 840), unreal.MaterialProperty.MP_REFRACTION)

# A 0.4cm shell increases the 3.2cm visual diameter to 4cm: one quarter of
# the old 16cm sphere. Purely visual; flight and collision stay unchanged.
vertex_normal = node(unreal.MaterialExpressionVertexNormalWS, -600, 1040)
expansion = node(unreal.MaterialExpressionMultiply, -100, 1040)
connect(vertex_normal, '', expansion, 'A')
connect(scalar('ShellExpansionCm', .4, -600, 1180), '', expansion, 'B')
output(expansion, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)

errors = edit.recompile_material(material)
if errors:
    raise RuntimeError('Auto-attack material compile failed: '+str(errors))
if not unreal.EditorAssetLibrary.save_loaded_asset(material):
    raise RuntimeError('Auto-attack material could not be saved')
unreal.log('[CelestAutoAttack] Refractive air material saved: '+path)
