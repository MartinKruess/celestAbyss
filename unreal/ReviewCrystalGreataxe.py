"""Create the greataxe comparison scene and capture two editor views."""
import time
from pathlib import Path
import unreal

root=Path(__file__).resolve().parent.parent
assert Path(unreal.Paths.project_dir()).resolve()==root/"tmp/DownloadedAnimationReview"
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assets=unreal.EditorAssetLibrary
level="/Game/Combat/Previews/L_CrystalGreataxeDraft"
assert not assets.does_asset_exist(level), "The preview level already exists"
assert levels.new_level(level)
V=unreal.Vector
R=unreal.Rotator
def spawn(cls, point, label):
    actor=actors.spawn_actor_from_class(cls,V(*point))
    actor.set_actor_label(label)
    return actor
axe=unreal.load_asset("/Game/Combat/Weapons/CrystalGreataxe/Draft/SM_CrystalGreataxe")
assert axe
floor=spawn(unreal.StaticMeshActor,(0,0,-1),"Scale review floor")
floor.static_mesh_component.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Plane"))
floor.set_actor_scale3d(V(20,20,1))
for rotation,intensity in [(R(pitch=-33,yaw=52),4.5),(R(pitch=-55,yaw=-135),2.5),(R(pitch=-28,yaw=-50),2.0)]:
    light=spawn(unreal.DirectionalLight,(0,0,300),"Review light")
    light.set_actor_rotation(rotation,False)
    light.light_component.set_editor_property("intensity",intensity)
def weapon(point,label):
    actor=spawn(unreal.StaticMeshActor,point,label)
    component=actor.static_mesh_component
    component.set_static_mesh(axe)
    component.set_mobility(unreal.ComponentMobility.MOVABLE)
    component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    return actor
weapon((-70,0,65),"Crystal greataxe - full silhouette")
dummy=spawn(unreal.SkeletalMeshActor,(72,0,0),"Quinn - two-hand scale check")
dummy.set_actor_rotation(R(yaw=135),False)
body=dummy.skeletal_mesh_component
body.set_skeletal_mesh_asset(unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"))
body.set_editor_property("disable_post_process_blueprint",True)
pose=unreal.load_asset("/Game/Combat/Animations/Adventurer/Stances/A_Adventurer_Fight_SwordPose")
assert pose
body.override_animation_data(pose,False,False,0.,1.)
unreal.CelestBreathingEditorLibrary.preview_animation_pose(body,pose,0.)
held=weapon((72,0,80),"Crystal greataxe - provisional hand dock")
held.attach_to_component(body,"hand_r",unreal.AttachmentRule.KEEP_RELATIVE,unreal.AttachmentRule.KEEP_RELATIVE,unreal.AttachmentRule.KEEP_RELATIVE,False)
dock=R(pitch=-7.139466,yaw=-89.655490,roll=-11.026072)
component=held.static_mesh_component
component.set_editor_property("relative_location",V(-5.334180,.749573,-6.240226)-dock.quaternion().rotate_vector(V(0,0,13)))
component.set_editor_property("relative_rotation",dock)
out=root/"unreal/ArtSource/Weapons/CrystalGreataxe/Review"
out.mkdir(exist_ok=True)
for command in ("r.EyeAdaptationQuality 0","ShowFlag.Billboard 0","ShowFlag.Grid 0"):
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),command)
views=[("Front",(-15,-230,115),(-8,0,92)),("Dreiviertel",(-122,-208,130),(-12,0,94))]
def camera(index):
    _,eye,focus=views[index]
    editor.set_level_viewport_camera_info(V(*eye),unreal.MathLibrary.find_look_at_rotation(V(*eye),V(*focus)))
camera(0)
assert levels.save_current_level()
state={"index":0,"time":time.monotonic(),"capture":False}
def tick(delta):
    if time.monotonic()-state["time"]<2.0:
        return
    if not state["capture"]:
        file=out/(views[state["index"]][0]+".png")
        unreal.AutomationLibrary.take_high_res_screenshot(1440,1000,str(file))
        state.update(capture=True,time=time.monotonic())
    elif state["index"]+1<len(views):
        state.update(index=state["index"]+1,capture=False,time=time.monotonic())
        camera(state["index"])
    else:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log("[CrystalGreataxe] Captured both review angles")
        unreal.SystemLibrary.quit_editor()
handle=unreal.register_slate_post_tick_callback(tick)
