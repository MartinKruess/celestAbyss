import unreal,json
from pathlib import Path
bp=unreal.load_asset('/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter')
cdo=unreal.get_default_object(bp.generated_class())
mesh=cdo.get_component_by_class(unreal.SkeletalMeshComponent)
report={}
for key in ['skeletal_mesh_asset','anim_class']:
    obj=mesh.get_editor_property(key);report[key]=obj.get_path_name() if obj else None
Path('D:/Projects/celestAbyss/tmp/cast-rig-inspection.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestCast] Rig inspection saved.')
