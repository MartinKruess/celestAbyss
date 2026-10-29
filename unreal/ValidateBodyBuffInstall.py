"""Validate installed physical effects, then restore development selection."""
import json, runpy
from pathlib import Path
import unreal
assert unreal.CelestBodyBuffVisual
animation=unreal.load_asset('/Game/Combat/Animations/Prototypes/A_PhysicalBuffBrace_Draft')
assert animation and animation.get_skeleton()
mesh=unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
assert mesh and mesh.get_editor_property('skeleton')==animation.get_skeleton()
material=unreal.load_asset('/Game/Combat/SelfBuffs/Drafts/M_PhysicalBuffVeil')
assert material
parameters={str(e.get_editor_property('parameter_name')) for e in unreal.MaterialEditingLibrary.get_material_expressions(material)
 if isinstance(e,(unreal.MaterialExpressionScalarParameter,unreal.MaterialExpressionVectorParameter))}
assert {'Tint','Opacity','Age','EffectOrigin','EffectRight','EffectForward','EffectScale'}<=parameters
assert unreal.load_asset('/Game/Combat/SelfBuffs/Drafts/M_PhysicalBuffEmber')
Path('D:/Projects/celestAbyss/tmp/body-buff-installed-validation.json').write_text(json.dumps({
 'nativeClass':True,'animation':animation.get_path_name(),'skeletonCompatible':True,
 'flameParameters':sorted(parameters),'bodyGestureSeconds':.5,'effectSeconds':1.2,
 'physicalAttack':'red','physicalDefense':'orange','magic':'pending separate effects','personalPlayTest':'pending'},indent=2))
unreal.log('[CelestBodyBuff] Installed references and skeleton validated; red/orange only.')
runpy.run_path(str(Path(__file__).with_name('DevelopmentEntry.py')),run_name='__body_buff_entry__')
