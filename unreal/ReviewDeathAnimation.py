"""Review the existing, unmodified death clip from front, side and above."""
import time
from pathlib import Path
import unreal
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert not editor.get_game_world(), 'Use a separate editor review, never an active player.'
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.new_level('/Game/Combat/Previews/L_DeathAnimation_Review_'+str(time.time_ns()))
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
floor=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(0,0,-1))
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(unreal.Vector(8,8,1))
light=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,400))
light.set_actor_rotation(unreal.Rotator(pitch=-40,yaw=-30),False);light.light_component.set_editor_property('intensity',4.)
character=actors.spawn_actor_from_class(unreal.SkeletalMeshActor,unreal.Vector(0,0,0))
component=character.skeletal_mesh_component
component.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'))
animation=unreal.load_asset('/Game/Combat/Animations/Wizard/A_Herby_DieAnim')
assert animation.get_skeleton()==component.get_editor_property('skeletal_mesh_asset').get_editor_property('skeleton')
component.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
component.set_animation(animation);component.set_update_animation_in_editor(True);component.play(False);component.set_play_rate(0.)
component.set_editor_property('disable_post_process_blueprint',True)
component.set_editor_property('visibility_based_anim_tick_option',unreal.VisibilityBasedAnimTickOption.ALWAYS_TICK_POSE_AND_REFRESH_BONES)
pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(animation,0.,unreal.AnimPoseEvaluationOptions())
pr=unreal.AnimPoseExtensions.get_bone_pose(pose,'upperarm_r',unreal.AnimPoseSpaces.WORLD).translation
pl=unreal.AnimPoseExtensions.get_bone_pose(pose,'upperarm_l',unreal.AnimPoseSpaces.WORLD).translation
right=unreal.Vector(pr.x-pl.x,pr.y-pl.y,0).normal();forward=unreal.Vector(right.y,-right.x,0);up=unreal.Vector(0,0,1)
views=[forward*310-right*90+up*145,right*310+up*140,forward*5+up*390]
shots=[(.15,0,'start'),(.45,0,'fall'),(animation.get_play_length()-.001,0,'front'),
       (animation.get_play_length()-.001,1,'side'),(animation.get_play_length()-.001,2,'top')]
stage={'i':0,'shot':False,'time':time.monotonic()}
def select():
    seconds,view,label=shots[stage['i']];unreal.CelestBreathingEditorLibrary.preview_animation_pose(component,animation,seconds)
    editor.set_level_viewport_camera_info(views[view],unreal.MathLibrary.find_look_at_rotation(views[view],unreal.Vector(0,0,65)))
def tick(delta):
    unreal.CelestBreathingEditorLibrary.preview_animation_pose(component,animation,shots[stage['i']][0])
    elapsed=time.monotonic()-stage['time']
    if elapsed>2 and not stage['shot']:
        unreal.AutomationLibrary.take_high_res_screenshot(1400,1000,'D:/Projects/celestAbyss/tmp/death-animation-'+shots[stage['i']][2]+'.png')
        stage.update({'shot':True,'time':time.monotonic()})
    elif elapsed>2 and stage['shot']:
        if stage['i']+1<len(shots):
            stage.update({'i':stage['i']+1,'shot':False,'time':time.monotonic()});select()
        else:
            unreal.unregister_slate_post_tick_callback(unreal._celest_death_review)
            level.save_current_level();unreal.log('[CelestDeath] Existing clip review captured.')
            if '-CelestDeathReviewExit' in unreal.SystemLibrary.get_command_line():unreal.SystemLibrary.quit_editor()
select()
for cmd in ('r.EyeAdaptationQuality 0','ShowFlag.Billboard 0','ShowFlag.Grid 0'):
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),cmd)
unreal._celest_death_review=unreal.register_slate_post_tick_callback(tick)
