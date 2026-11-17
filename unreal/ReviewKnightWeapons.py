"""Capture candidate phases in an isolated editor; no gameplay or account access."""
import json,time
from pathlib import Path
import unreal
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'tmp/DownloadedAnimationReview').resolve()
entries=[{'asset': '/Game/Weapon_Shield_Animations/Animations/Downloads/A_SwordShield_Attack_Quinn.A_SwordShield_Attack_Quinn', 'seconds': 1.7333333492279053}, {'asset': '/Game/Weapon_Shield_Animations/Animations/Downloads/A_SwordShield_Slash_Quinn.A_SwordShield_Slash_Quinn', 'seconds': 3.5333333015441895}]
shots_dir=root/'tmp/knight-weapon-frames';shots_dir.mkdir(exist_ok=True)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert not editor.get_game_world()
assert level.new_level('/Temp/BoundShotReview_'+str(time.time_ns()))
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
floor=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(0,0,-1))
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(unreal.Vector(20,20,1))
light=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,500))
light.set_actor_rotation(unreal.Rotator(pitch=-40,yaw=-30),False);light.light_component.set_editor_property('intensity',5.)
fill=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,400))
fill.set_actor_rotation(unreal.Rotator(pitch=-35,yaw=150),False);fill.light_component.set_editor_property('intensity',3.)
actor=actors.spawn_actor_from_class(unreal.SkeletalMeshActor,unreal.Vector(0,0,0))
mesh=actor.skeletal_mesh_component
mesh.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'))
for slot in range(mesh.get_num_materials()):mesh.set_material(slot,unreal.load_asset('/Engine/BasicShapes/BasicShapeMaterial'))
mesh.set_editor_property('disable_post_process_blueprint',True)
mesh.set_update_animation_in_editor(True)
mesh.set_editor_property('visibility_based_anim_tick_option',unreal.VisibilityBasedAnimTickOption.ALWAYS_TICK_POSE_AND_REFRESH_BONES)
weapons=[]
for side,name in [('r','SM_KnightSword'),('l','SM_KnightShield')]:
 w=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector())
 w.static_mesh_component.set_static_mesh(unreal.load_asset('/Game/Combat/Weapons/Knight/Prototype/'+name))
 weapons.append((side,w))
def dock_weapons():
 for side,w in weapons:
  hand=mesh.get_socket_transform('hand_'+side,unreal.RelativeTransformSpace.RTS_WORLD)
  index=mesh.get_socket_location('index_01_'+side);pinky=mesh.get_socket_location('pinky_01_'+side)
  center=(index+pinky)*.5
  z=unreal.MathLibrary.normal(index-pinky)
  y=unreal.MathLibrary.normal(center-hand.translation)
  rot=unreal.MathLibrary.make_rot_from_zy(z,y)
  w.set_actor_location_and_rotation(center-(center-hand.translation)*.18,rot,False,False)
shots=[];phases=[0.,.2,.4,.6,.8,.999]
critical=('Dual_Weapon','rotier','Sword_And_Shield','Standing_2H')
for i,entry in enumerate(entries):
    animation=unreal.load_asset(entry['asset']);assert animation.get_skeleton()==mesh.get_editor_property('skeletal_mesh_asset').get_editor_property('skeleton')
    entry['phasePelvis']=[]
    for phase in phases:
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(animation,phase*animation.get_play_length(),unreal.AnimPoseEvaluationOptions())
        pelvis=unreal.AnimPoseExtensions.get_bone_pose(pose,'pelvis',unreal.AnimPoseSpaces.WORLD).translation
        entry['phasePelvis'].append([pelvis.x,pelvis.y,pelvis.z])
    for j,phase in enumerate(phases):shots.append((i,j,phase,0))
    if True:
        for j,phase in enumerate([.4,.6]):shots.append((i,6+j,phase,1))
        shots.append((i,8,.4,2))
state={'index':0,'at':time.monotonic(),'shot':False}
def select():
    i,j,phase,view=shots[state['index']]
    entry=entries[i];animation=unreal.load_asset(entry['asset'])
    unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,animation,phase*animation.get_play_length())
    points=entry['phasePelvis'];center=unreal.Vector((min(p[0] for p in points)+max(p[0] for p in points))*.5,(min(p[1] for p in points)+max(p[1] for p in points))*.5,90)
    distance=max(240.,max(max(p[k] for p in points)-min(p[k] for p in points) for k in [0,1])*.7+180.)
    offsets=[unreal.Vector(distance,-distance*.35,50),unreal.Vector(0,distance,50),unreal.Vector(1,0,distance+100)]
    location=center+offsets[view]
    editor.set_level_viewport_camera_info(location,unreal.MathLibrary.find_look_at_rotation(location,center))
def tick(delta):
    i,j,phase,view=shots[state['index']]
    unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,unreal.load_asset(entries[i]['asset']),phase*entries[i]['seconds'])
    dock_weapons()
    elapsed=time.monotonic()-state['at']
    if not state['shot'] and elapsed>.5:
        unreal.AutomationLibrary.take_high_res_screenshot(800,600,str(shots_dir/f'{i:02d}-{j:02d}.png'))
        state.update(shot=True,at=time.monotonic())
    elif state['shot'] and elapsed>.4:
        if state['index']+1<len(shots):state.update(index=state['index']+1,shot=False,at=time.monotonic());select()
        else:
            unreal.unregister_slate_post_tick_callback(unreal._download_review_tick)
            (root/'tmp/knight-weapons-review.json').write_text(json.dumps(entries,indent=2))
            unreal.log('[CelestDownloads] All candidate phase screenshots captured.')
            unreal.SystemLibrary.quit_editor()
select()
for command in ['r.EyeAdaptationQuality 0','ShowFlag.Billboard 0','ShowFlag.Grid 0']:
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),command)
unreal._download_review_tick=unreal.register_slate_post_tick_callback(tick)
