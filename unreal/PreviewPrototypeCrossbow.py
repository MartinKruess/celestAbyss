"""Open the separate crossbow model review without starting gameplay."""
import unreal
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if editor.get_game_world():raise RuntimeError('Stop gameplay before opening the model review')
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Combat/Previews/L_PrototypeCrossbow')
editor.set_level_viewport_camera_info(unreal.Vector(170,-240,230),unreal.Rotator(pitch=-24,yaw=125))
unreal.get_editor_subsystem(unreal.EditorActorSubsystem).clear_actor_selection_set()
world=editor.get_editor_world()
for command in ['r.EyeAdaptationQuality 0','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0']:
    unreal.SystemLibrary.execute_console_command(world,command)
