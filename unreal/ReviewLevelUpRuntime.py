"""Render the gameplay actor in an isolated, unsaved preview world."""
import time
from pathlib import Path
import unreal
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
root=Path('D:/Projects/celestAbyss');out=root/'tmp/level-up-runtime-review';out.mkdir(exist_ok=True)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert Path(unreal.Paths.project_dir()).resolve()==(root/'unreal/FrontendApiHost').resolve()
assert not editor.get_game_world()
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.new_level('/Game/Combat/Previews/L_LevelUpRuntimeReview_'+str(time.time_ns()))
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
floor=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(0,0,-1))
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(unreal.Vector(12,12,1))
for yaw,intensity in [(-35,3),(140,1.5)]:
    light=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,500))
    light.set_actor_rotation(unreal.Rotator(pitch=-40,yaw=yaw),False)
    light.light_component.set_editor_property('intensity',intensity)
recipient=actors.spawn_actor_from_class(unreal.SkeletalMeshActor,unreal.Vector())
recipient.skeletal_mesh_component.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'))
clip=unreal.load_asset('/Game/Combat/Animations/Prototypes/A_SelfBuffGather_Draft')
unreal.CelestBreathingEditorLibrary.preview_animation_pose(recipient.skeletal_mesh_component,clip,0.)
viewer=actors.spawn_actor_from_class(unreal.PlayerController,unreal.Vector())
fx=actors.spawn_actor_from_class(unreal.load_class(None,'/Script/CelestFrontendApi.CelestLevelUpVisual'),unreal.Vector())
fx.start_for_owner(recipient,15,viewer)
cam=unreal.Vector(360,-260,250)
editor.set_level_viewport_camera_info(cam,unreal.MathLibrary.find_look_at_rotation(cam,unreal.Vector(0,0,135)))
for cmd in ['r.EyeAdaptationQuality 0','r.ScreenPercentage 100','ShowFlag.Billboard 0','ShowFlag.Grid 0','r.BloomQuality 5']:
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),cmd)
actors.clear_actor_selection_set()
shots=[(.65,'rising'),(1.8,'level15'),(3.1,'held-level15')]
state={'i':0,'shot':False,'at':time.monotonic()}
fx.preview_at(shots[0][0],cam)
def tick(delta):
    elapsed=time.monotonic()-state['at']
    fx.preview_at(shots[state['i']][0],cam)
    # World-space widgets need their render target ticked in the editor.
    for widget in fx.get_components_by_class(unreal.WidgetComponent):
        widget.request_render_update()
    if not state['shot'] and elapsed>(10 if state['i']==0 else 1):
        unreal.AutomationLibrary.take_high_res_screenshot(1100,900,str(out/(shots[state['i']][1]+'.png')))
        state.update(shot=True,at=time.monotonic())
    elif state['shot'] and elapsed>1:
        state['i']+=1
        if state['i']==len(shots):
            unreal.unregister_slate_post_tick_callback(unreal._celest_levelup_runtime_review)
            unreal.SystemLibrary.quit_editor();return
        fx.preview_at(shots[state['i']][0],cam);state.update(shot=False,at=time.monotonic())
unreal._celest_levelup_runtime_review=unreal.register_slate_post_tick_callback(tick)
