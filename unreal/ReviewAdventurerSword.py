"""Persistent draft sword and back-carry review, isolated from gameplay."""
import json
import time
from pathlib import Path
import unreal

root=Path(__file__).resolve().parent.parent
assert Path(unreal.Paths.project_dir()).resolve()==root/'tmp/DownloadedAnimationReview'
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assert not editor.get_game_world()
level='/Game/Combat/Previews/L_AdventurerSwordDraft'
if unreal.EditorAssetLibrary.does_asset_exist(level):
    assert levels.load_level(level)
    for old in actors.get_all_level_actors():actors.destroy_actor(old)
else:
    assert levels.new_level(level)
def spawn(cls,pos,label):
    a=actors.spawn_actor_from_class(cls,unreal.Vector(*pos));a.set_actor_label(label);return a
floor=spawn(unreal.StaticMeshActor,(0,0,-1),'Review floor')
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(unreal.Vector(10,10,1))
for yaw,power in [(-35,5),(145,3)]:
    a=spawn(unreal.DirectionalLight,(0,0,400),'Review light')
    a.set_actor_rotation(unreal.Rotator(pitch=-40,yaw=yaw),False)
    a.light_component.set_editor_property('intensity',power)
dummy=spawn(unreal.SkeletalMeshActor,(0,0,0),'Adventurer - Idle back carry DRAFT')
mesh=dummy.skeletal_mesh_component
mesh.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'))
mesh.set_editor_property('disable_post_process_blueprint',True)
clip=unreal.load_asset('/Game/Combat/Animations/Knight/Drafts/A_Knight_Idle_Draft')
assert clip
mesh.override_animation_data(clip,True,False,0.,1.)
unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,0.)
sword=spawn(unreal.StaticMeshActor,(22,-18,146),'Adventurer greatsword - back draft')
sword.static_mesh_component.set_static_mesh(unreal.load_asset('/Game/Combat/Weapons/Adventurer/Draft/SM_AdventurerGreatsword'))
sword.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
sword.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
# This saved idle pose faces +Y. Blade goes down toward the left hip; flat blade face parallel to back.
rot=unreal.MathLibrary.make_rot_from_zy(unreal.Vector(-.40,0,-.916515),unreal.Vector(0,-1,0))
sword.set_actor_rotation(rot,False)
sword.attach_to_component(mesh,'spine_03',unreal.AttachmentRule.KEEP_WORLD,unreal.AttachmentRule.KEEP_WORLD,unreal.AttachmentRule.KEEP_WORLD,False)
display=spawn(unreal.StaticMeshActor,(0,-120,29),'Greatsword - separate shape review')
display.static_mesh_component.set_static_mesh(sword.static_mesh_component.get_editor_property('static_mesh'))
display.set_actor_rotation(unreal.Rotator(yaw=90),False)
reference=spawn(unreal.StaticMeshActor,(0,-175,29),'Knight one-hand sword - size comparison')
reference.static_mesh_component.set_static_mesh(unreal.load_asset('/Game/Combat/Weapons/Knight/Prototype/SM_KnightSword'))
reference.set_actor_rotation(unreal.Rotator(yaw=90),False)
for pos,text in [((20,-120,6),'145 cm / two hands'),((20,-175,6),'100 cm / one hand')]:
    label=spawn(unreal.TextRenderActor,pos,text);label.text_render.set_text(text);label.text_render.set_world_size(9)
views=[('back',(120,-300,170),(0,0,100)),('side',(310,60,155),(0,0,100)),('front',(60,300,160),(0,0,100)),('comparison',(-300,-185,150),(0,-145,80))]
out=root/'tmp/adventurer-sword-review';out.mkdir(exist_ok=True)
def camera(i):
    _,eye,target=views[i];eye=unreal.Vector(*eye)
    editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,unreal.Vector(*target)))
camera(0)
for command in ['r.EyeAdaptationQuality 0','ShowFlag.Billboard 0','ShowFlag.Grid 0']:
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),command)
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
c=sword.get_editor_property('root_component')
report=dict(level=level,clip=clip.get_path_name(),sword=sword.static_mesh_component.get_editor_property('static_mesh').get_path_name(),bone='spine_03',relativePosition=list(c.get_editor_property('relative_location').to_tuple()),relativeRotation=list(c.get_editor_property('relative_rotation').to_tuple()),status='draft preview only; no gameplay binding or draw animation')
(root/'unreal/ArtSource/Weapons/Adventurer20261106/back-carry.json').write_text(json.dumps(report,indent=2))
state=dict(index=0,at=time.monotonic(),shot=False)
def tick(dt):
    unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,0.)
    if time.monotonic()-state['at']<1.5:return
    if not state['shot']:
        unreal.AutomationLibrary.take_high_res_screenshot(1280,960,str(out/(views[state['index']][0]+'.png')))
        state.update(shot=True,at=time.monotonic())
    elif state['index']+1<len(views):
        state.update(index=state['index']+1,shot=False,at=time.monotonic());camera(state['index'])
    else:
        camera(0);unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
        unreal.unregister_slate_post_tick_callback(unreal._adventurer_sword_tick)
        unreal.SystemLibrary.quit_editor()
unreal._adventurer_sword_tick=unreal.register_slate_post_tick_callback(tick)
