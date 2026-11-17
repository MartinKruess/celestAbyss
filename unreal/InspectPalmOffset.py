import unreal,json
from pathlib import Path
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
mesh=unreal.GameplayStatics.get_player_character(world,0).get_component_by_class(unreal.SkeletalMeshComponent)
hand=mesh.get_socket_transform('hand_r',unreal.RelativeTransformSpace.RTS_WORLD)
report={}
for bone in ['middle_01_r','index_01_r','pinky_01_r']:
    point=unreal.MathLibrary.inverse_transform_location(hand,mesh.get_socket_location(bone))
    report[bone]=list(point.to_tuple())
Path('D:/Projects/celestAbyss/tmp/hand-palm-offset.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestMagicCheck] Palm coordinates saved.')
