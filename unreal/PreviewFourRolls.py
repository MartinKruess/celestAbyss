"""Four existing candidates, independent looping preview; source assets unchanged."""
import unreal,time
from pathlib import Path
assert Path(unreal.Paths.project_dir()).resolve()==Path('D:/Projects/celestAbyss/unreal/FrontendApiHost').resolve()
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert not editor.get_game_world()
assert level.new_level('/Temp/FourRollsPreview')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
floor=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(0,0,-2))
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(unreal.Vector(35,35,1))
for yaw,power in [(-30,5),(150,3)]:
 light=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,600))
 light.set_actor_rotation(unreal.Rotator(pitch=-45,yaw=yaw),False)
 light.light_component.set_editor_property('intensity',power)
rows=[]
for i,name in enumerate(['roll_forward','Front_Flip','Run_To_Flip','Stand_To_Roll']):
 clip=unreal.load_asset('/Game/Combat/Animations/Candidates/Mixamo20261029/A_Mixamo_'+name);assert clip
 samples=[]
 for j in range(31):
  pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.get_play_length()*j/30,unreal.AnimPoseEvaluationOptions())
  samples.append(unreal.AnimPoseExtensions.get_bone_pose(pose,'pelvis',unreal.AnimPoseSpaces.WORLD).translation)
 cx=(min(p.x for p in samples)+max(p.x for p in samples))/2
 cy=(min(p.y for p in samples)+max(p.y for p in samples))/2
 actor=actors.spawn_actor_from_class(unreal.SkeletalMeshActor,unreal.Vector(-cx,(i-1.5)*430-cy,0))
 actor.set_actor_label(str(i+1)+' - '+name)
 mesh=actor.skeletal_mesh_component
 mesh.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'))
 for slot in range(mesh.get_num_materials()):mesh.set_material(slot,unreal.load_asset('/Engine/BasicShapes/BasicShapeMaterial'))
 mesh.set_editor_property('disable_post_process_blueprint',True)
 mesh.set_update_animation_in_editor(True)
 mesh.override_animation_data(clip,True,True,0,1)
 rows.append((mesh,clip))
 label=actors.spawn_actor_from_class(unreal.TextRenderActor,unreal.Vector(270,(i-1.5)*430,8))
 label.text_render.set_text(str(i+1)+'  '+name.replace('_',' '))
 label.text_render.set_world_size(22)
 label.set_actor_rotation(unreal.Rotator(yaw=0),False)
start=time.monotonic()
def tick(dt):
 t=(time.monotonic()-start)%3.3
 for mesh,clip in rows:
  unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,min(t,clip.get_play_length()-.001))
unreal._four_rolls_tick=unreal.register_slate_post_tick_callback(tick)
eye=unreal.Vector(1500,0,1000);center=unreal.Vector(0,0,90)
editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,center))
unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),'r.EyeAdaptationQuality 0')
unreal.log('FOUR_ROLLS_PREVIEW_READY: 1 roll_forward | 2 Front Flip | 3 Run To Flip | 4 Stand To Roll. Original speed; synchronized start every 3.3 seconds.')
