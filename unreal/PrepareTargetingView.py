"""Aim the local test camera at both fixtures; no combat RPCs or persistent callback."""
import unreal,math
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
pc=unreal.GameplayStatics.get_player_controller(world,0)
pawn=unreal.GameplayStatics.get_player_character(world,0)
targets=unreal.GameplayStatics.get_all_actors_of_class(world,unreal.load_class(None,'/Script/CelestFrontendApi.CelestTrainingTarget'))
if targets:
    centre=sum((t.get_actor_location() for t in targets),unreal.Vector())/len(targets)
    direction=centre-pawn.get_actor_location()
    pc.set_control_rotation(unreal.Rotator(pitch=-15,yaw=math.degrees(math.atan2(direction.y,direction.x)),roll=0))
unreal.log('[CelestTargetCheck] Camera prepared; no callback registered.')
