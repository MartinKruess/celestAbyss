"""Check installed references without entering play or activating a character buff."""
import json
from pathlib import Path
import unreal
assert unreal.CelestMovementBuffVisual, 'Native visual class missing'
animation=unreal.load_asset('/Game/Combat/Animations/Prototypes/A_SelfBuffGather_Draft')
assert animation and animation.get_skeleton(), 'Buff animation or skeleton missing'
materials={name:unreal.load_asset('/Game/Combat/SelfBuffs/Drafts/'+name)
           for name in ('M_SelfBuffBeam','M_SelfBuffGlow','M_MovementBuffMoteSoft')}
assert all(materials.values()), 'Installed material missing'
parameters={str(e.get_editor_property('parameter_name')) for e in
            unreal.MaterialEditingLibrary.get_material_expressions(materials['M_MovementBuffMoteSoft'])
            if isinstance(e,(unreal.MaterialExpressionScalarParameter,unreal.MaterialExpressionVectorParameter))}
assert {'Opacity','EffectOrigin','EffectRight','EffectForward','EffectScale'}<=parameters
report={'nativeClass':True,'animation':animation.get_path_name(),
        'skeleton':animation.get_skeleton().get_path_name(),
        'parameters':sorted(parameters),'personalPlayTest':'deferred'}
Path('D:/Projects/celestAbyss/tmp/movement-buff-installed-validation.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestMovementBuff] Installed references validated; no play session or buff activated.')
