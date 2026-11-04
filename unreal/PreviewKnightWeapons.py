import unreal,time
from pathlib import Path
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert levels.new_level('/Game/Combat/Previews/L_KnightWeapons')
def spawn_mesh(path,position,scale=(1,1,1)):
 a=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(*position));a.static_mesh_component.set_static_mesh(unreal.load_asset(path));a.set_actor_scale3d(unreal.Vector(*scale));return a
base='/Game/Combat/Weapons/Knight/Prototype/'
spawn_mesh(base+'SM_KnightSword',(-50,0,95))
spawn_mesh(base+'SM_KnightShield',(45,0,115))
for x in [-50,45]:spawn_mesh('/Engine/BasicShapes/Cube',(x,0,37.5),(.65,.55,.75))
spawn_mesh('/Engine/BasicShapes/Plane',(0,0,-1),(10,10,1))
for location,yaw,pitch,intensity in [((0,-150,350),65,-40,7),((0,180,300),-120,-35,4)]:
 a=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(*location));a.set_actor_rotation(unreal.Rotator(pitch=pitch,yaw=yaw),False);a.light_component.set_editor_property('intensity',intensity)
editor.set_level_viewport_camera_info(unreal.Vector(150,-290,190),unreal.MathLibrary.find_look_at_rotation(unreal.Vector(150,-290,190),unreal.Vector(0,0,105)))
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
state={'at':time.monotonic(),'shot':False}
def tick(dt):
 if not state['shot'] and time.monotonic()-state['at']>1:
  unreal.AutomationLibrary.take_high_res_screenshot(1200,900,'D:/Projects/celestAbyss/tmp/knight-weapons-preview.png');state['shot']=True;state['at']=time.monotonic()
 elif state['shot'] and time.monotonic()-state['at']>1:
  unreal.unregister_slate_post_tick_callback(unreal._knight_preview_tick);unreal.SystemLibrary.quit_editor()
unreal._knight_preview_tick=unreal.register_slate_post_tick_callback(tick)
