"""Persistent four-state knight mannequin scene; draft poses, no runtime replacement."""
import unreal,json,time
from pathlib import Path
root=Path('D:/Projects/celestAbyss');assert Path(unreal.Paths.project_dir()).resolve()==root/'tmp/DownloadedAnimationReview'
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
rows=json.loads((root/'tmp/knight-four-states.json').read_text());level='/Game/Combat/Previews/L_KnightStatesGripReview'
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert not editor.get_game_world()
if unreal.EditorAssetLibrary.does_asset_exist(level):
 assert levels.load_level(level)
 for old in actors.get_all_level_actors():actors.destroy_actor(old)
else:assert levels.new_level(level)
def spawn(cls,position,label):
 a=actors.spawn_actor_from_class(cls,unreal.Vector(*position));a.set_actor_label(label);return a
floor=spawn(unreal.StaticMeshActor,(0,-315,-2),'Knight review floor');floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'));floor.set_actor_scale3d(unreal.Vector(15,15,1))
for yaw,intensity in [(-40,5),(140,3)]:
 a=spawn(unreal.DirectionalLight,(0,0,450),'Review light');a.set_actor_rotation(unreal.Rotator(pitch=-40,yaw=yaw),False);a.light_component.set_editor_property('intensity',intensity)
entries=[]
for i,row in enumerate(rows):
 state=row['state'];origin=unreal.Vector(0,-i*210,0);clip=unreal.load_asset(row['asset']);assert clip
 a=spawn(unreal.SkeletalMeshActor,origin.to_tuple(),'%02d Knight - %s'%(i+1,state));a.set_actor_rotation(unreal.Rotator(yaw=-90),False);mesh=a.skeletal_mesh_component
 mesh.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'));mesh.set_editor_property('disable_post_process_blueprint',True);mesh.set_update_animation_in_editor(True)
 mesh.override_animation_data(clip,True,True,0.,1.);unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,0.)
 docks={}
 for side,name in [('r','SM_KnightSword'),('l','SM_KnightShield')]:
  w=spawn(unreal.StaticMeshActor,(0,0,0),'%s - %s'%(state,name));w.static_mesh_component.set_static_mesh(unreal.load_asset('/Game/Combat/Weapons/Knight/Prototype/'+name));w.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION);w.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
  if state=='Idle':
   bone='spine_03' if side=='l' else 'pelvis'
   pos=origin+unreal.Vector(-22,0,116) if side=='l' else origin+unreal.Vector(-5,-25,107)
   rot=unreal.MathLibrary.make_rot_from_zy(unreal.Vector(0,0,1),unreal.Vector(1,0,0)) if side=='l' else unreal.MathLibrary.make_rot_from_zy(unreal.Vector(.14,0,-.99),unreal.Vector(0,1,0))
  else:
   bone='lowerarm_l' if side=='l' else 'hand_r';hand=mesh.get_socket_transform('hand_'+side,unreal.RelativeTransformSpace.RTS_WORLD)
   center=(mesh.get_socket_location('index_01_'+side)+mesh.get_socket_location('pinky_01_'+side))*.5
   pos=center-(center-hand.translation)*.18
   if side=='r':rot=unreal.MathLibrary.make_rot_from_zy(unreal.MathLibrary.normal(mesh.get_socket_location('index_01_r')-mesh.get_socket_location('pinky_01_r')),unreal.MathLibrary.normal(center-hand.translation))
   else:
    # Front is local -Y; retain vertical heater silhouette and brace against forearm.
    front=unreal.Vector(0,-1,0) if state=='Prepare' else unreal.Vector(1,0,0)
    rot=unreal.MathLibrary.make_rot_from_zy(unreal.Vector(0,0,1),front*-1)
  w.set_actor_location_and_rotation(pos,rot,False,False);w.attach_to_component(mesh,bone,unreal.AttachmentRule.KEEP_WORLD,unreal.AttachmentRule.KEEP_WORLD,unreal.AttachmentRule.KEEP_WORLD,False)
  component=w.get_editor_property('root_component');docks[name]=dict(bone=bone,position=list(component.get_editor_property('relative_location').to_tuple()),rotation=list(component.get_editor_property('relative_rotation').to_tuple()))
 text=spawn(unreal.TextRenderActor,(65,-i*210,12),'Label - '+state);text.text_render.set_text('%02d  %s'%(i+1,state));text.text_render.set_world_size(17)
 entries.append(dict(state=state,mesh=mesh,clip=clip,docks=docks))
center=unreal.Vector(0,-315,95)
views=[(unreal.Vector(770,-315,330),'front'),(unreal.Vector(450,-850,260),'side'),(unreal.Vector(1,-315,950),'top')]
views.append((unreal.Vector(105,-100,125),'idle-belt',unreal.Vector(0,0,90)))
for entry in entries[1:]:
 target=(entry['mesh'].get_socket_location('hand_r')+entry['mesh'].get_socket_location('hand_l'))*.5
 views.append((target+unreal.Vector(-95,-35,25),entry['state'].lower()+'-grips',target))
def camera(i):
 eye=views[i][0];target=views[i][2] if len(views[i])>2 else center
 editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,target))
camera(0);unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
(root/'tmp/knight-state-review.json').write_text(json.dumps(dict(level=level,states=[dict(state=e['state'],docks=e['docks']) for e in entries],status='draft review, not gameplay bound'),indent=2))
state={'at':time.monotonic(),'index':0,'shot':False}
def tick(dt):
 for e in entries:unreal.CelestBreathingEditorLibrary.preview_animation_pose(e['mesh'],e['clip'],0.)
 if not state['shot'] and time.monotonic()-state['at']>.7:
  unreal.AutomationLibrary.take_high_res_screenshot(1600,900,str(root/'tmp'/('knight-states-'+views[state['index']][1]+'.png')));state.update(shot=True,at=time.monotonic())
 elif state['shot'] and time.monotonic()-state['at']>.5:
  if state['index']<len(views)-1:state.update(index=state['index']+1,shot=False,at=time.monotonic());camera(state['index'])
  else:
   camera(0);unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,True);unreal.unregister_slate_post_tick_callback(unreal._knight_states_tick);unreal.SystemLibrary.quit_editor()
unreal._knight_states_tick=unreal.register_slate_post_tick_callback(tick)
