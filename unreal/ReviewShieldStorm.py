"""Render shield-charge transition phases in the isolated host."""
import time,json
from pathlib import Path
import unreal
quinn='-CelestShieldQuinn' in unreal.SystemLibrary.get_command_line()
root=Path('D:/Projects/celestAbyss');out=root/('tmp/shield-storm/quinn-views' if quinn else 'tmp/shield-storm/views');out.mkdir(exist_ok=True)
assert Path(unreal.Paths.project_dir()).resolve()==(root/'unreal/FrontendApiHost').resolve()
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem);assert not editor.get_game_world()
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.new_level('/Game/Combat/Previews/L_ShieldStorm_QuinnReview' if quinn else '/Game/Combat/Previews/L_ShieldStorm_Review')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
floor=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(0,0,-1))
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'));floor.set_actor_scale3d(unreal.Vector(10,10,1))
for yaw,intensity in [(-30,5),(140,3)]:
    light=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,500));light.set_actor_rotation(unreal.Rotator(pitch=-40,yaw=yaw),False);light.light_component.set_editor_property('intensity',intensity)
actor=actors.spawn_actor_from_class(unreal.SkeletalMeshActor,unreal.Vector(0,0,0));mesh=actor.skeletal_mesh_component
mesh.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple' if quinn else '/Game/Weapon_Shield_Animations/Mesh/SK_Mannequin'))
mesh.set_editor_property('disable_post_process_blueprint',True);mesh.set_update_animation_in_editor(True)
mesh.set_editor_property('visibility_based_anim_tick_option',unreal.VisibilityBasedAnimTickOption.ALWAYS_TICK_POSE_AND_REFRESH_BONES)
clip=unreal.load_asset('/Game/Combat/Animations/Shield/A_ShieldStorm_Quinn' if quinn else '/Game/Combat/Animations/Prototypes/A_ShieldStorm_RunInsert_Draft')
pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,0,unreal.AnimPoseEvaluationOptions())
pr=unreal.AnimPoseExtensions.get_bone_pose(pose,'upperarm_r',unreal.AnimPoseSpaces.WORLD).translation
pl=unreal.AnimPoseExtensions.get_bone_pose(pose,'upperarm_l',unreal.AnimPoseSpaces.WORLD).translation
right=unreal.Vector(pr.x-pl.x,pr.y-pl.y,0).normal();forward=unreal.Vector(right.y,-right.x,0)
center=unreal.Vector(0,0,88)
views=[forward*300+unreal.Vector(0,0,125),right*300+unreal.Vector(0,0,125),forward*2+unreal.Vector(0,0,420)]
frames=[3,5,8,12,16,23,39,41,44,46,50,56]
shots=[(f,v) for v in range(3) for f in frames]
state={'i':0,'shot':False,'at':time.monotonic()}
def select():
    frame,view=shots[state['i']]
    unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,frame/30)
    editor.set_level_viewport_camera_info(views[view],unreal.MathLibrary.find_look_at_rotation(views[view],center))
def tick(delta):
    frame,view=shots[state['i']]
    unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,frame/30)
    elapsed=time.monotonic()-state['at']
    if not state['shot'] and elapsed>.4:
        unreal.AutomationLibrary.take_high_res_screenshot(720,640,str(out/f'v{view}-f{frame:02d}.png'))
        state.update(shot=True,at=time.monotonic())
    elif state['shot'] and elapsed>.3:
        if state['i']+1<len(shots):state.update(i=state['i']+1,shot=False,at=time.monotonic());select()
        else:
            unreal.unregister_slate_post_tick_callback(unreal._shield_storm_review)
            level.save_current_level()
            (out.parent/('quinn-visual-capture.json' if quinn else 'visual-capture.json')).write_text(json.dumps({'shots':shots,'sourceSkeletonOnly':not quinn,'shieldPropAttached':False}))
            unreal.SystemLibrary.quit_editor()
for command in ['r.EyeAdaptationQuality 0','ShowFlag.Billboard 0','ShowFlag.Grid 0']:
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),command)
select();unreal._shield_storm_review=unreal.register_slate_post_tick_callback(tick)
