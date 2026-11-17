"""Prepare a readable local camera for manual live checks with skill keys 2 and 3."""
import unreal,time,json
from pathlib import Path
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
w=editor.get_game_world();assert w
pc=unreal.GameplayStatics.get_player_controller(w,0);pawn=unreal.GameplayStatics.get_player_pawn(w,0);assert pawn
all_targets=unreal.GameplayStatics.get_all_actors_of_class(w,unreal.CelestTrainingTarget)
target=min(all_targets,key=lambda a:(a.get_actor_location()-pawn.get_actor_location()).length())
origin=pawn.get_actor_location();goal=target.get_actor_location();normal=(origin-goal);normal.z=0;normal=normal.normal()
arm=pawn.get_component_by_class(unreal.SpringArmComponent)
old_collision=arm.get_editor_property('do_collision_test') if arm else True
if arm:arm.set_editor_property('do_collision_test',True)
pc.set_control_rotation(unreal.Rotator(pitch=-25,yaw=unreal.MathLibrary.find_look_at_rotation(origin,goal).yaw))
output=Path('D:/Projects/celestAbyss/tmp/breaker-vfx-live');output.mkdir(parents=True,exist_ok=True)
unreal.log('[BreakerLive] view prepared; use normal skill keys 2 and 3')
