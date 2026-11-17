"""Local editor-only placement review, not a server mark or gameplay activation."""
import math,time,json
from pathlib import Path
import unreal

editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if editor.get_game_world():raise RuntimeError('Stop PIE before opening the placement review')
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages():raise RuntimeError('Save the current map first')
if getattr(unreal,'_soul_target_review_tick',None):
    unreal.unregister_slate_post_tick_callback(unreal._soul_target_review_tick)
    unreal._soul_target_review_tick=None
LEVEL='/Game/Combat/Previews/L_SoulMarkerOverTarget'
if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):levels.load_level(LEVEL)
elif not levels.new_level(LEVEL):raise RuntimeError('Cannot create placement review')
for actor in actors.get_all_level_actors():
    if 'SoulTargetReview' in actor.tags:actors.destroy_actor(actor)
def spawn(cls,position,label):
    a=actors.spawn_actor_from_class(cls,unreal.Vector(*position))
    a.set_actor_location(unreal.Vector(*position),False,False)
    a.set_actor_label(label);a.tags=['SoulTargetReview'];return a
mesh=unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
if not mesh:raise RuntimeError('Existing Quinn size reference missing')
target=spawn(unreal.SkeletalMeshActor,(0,0,0),'Humanoid size reference - not a gameplay enemy')
target.skeletal_mesh_component.set_skeletal_mesh_asset(mesh)
target.set_actor_rotation(unreal.Rotator(pitch=0,yaw=-90,roll=0),False)
idle=unreal.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle')
if idle:
    target.skeletal_mesh_component.set_editor_property('disable_post_process_blueprint',True)
    unreal.CelestBreathingEditorLibrary.preview_animation_pose(target.skeletal_mesh_component,idle,0.)
origin,extent=target.get_actor_bounds(False)
top=origin.z+extent.z
SIZE=45.;CLEARANCE=15.;VISIBLE_SECONDS=5.
# Lowest rendered tip is at q.y=-.98, not the plane's invisible edge.
bottom_extent=SIZE*.5*.98
marker=spawn(unreal.StaticMeshActor,(origin.x,origin.y,top+CLEARANCE+bottom_extent),'Soul marker - 15 cm clearance - five second editor preview')
component=marker.static_mesh_component
component.set_mobility(unreal.ComponentMobility.MOVABLE)
component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
component.set_material(0,unreal.load_asset('/Game/Combat/VFX/Souls/MI_SoulMarker_Turquoise'))
component.set_editor_property('cast_shadow',False)
component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
marker.set_actor_scale3d(unreal.Vector(SIZE/100,SIZE/100,1))
for yaw,strength in [(-40,4),(140,2)]:
    light=spawn(unreal.DirectionalLight,(0,0,500),'Placement review light')
    light.set_actor_rotation(unreal.Rotator(pitch=-35,yaw=yaw,roll=0),False)
    light.light_component.set_editor_property('intensity',strength)
    light.light_component.set_editor_property('forward_shading_priority',1 if yaw==-40 else 0)
floor=spawn(unreal.StaticMeshActor,(0,0,origin.z-extent.z-1),'Placement review floor')
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(unreal.Vector(15,15,1))
distance=max(330.,extent.z*4)
look=unreal.Vector(origin.x,origin.y,top*.6)
camera=look+unreal.Vector(distance*.35,-distance,distance*.23)
rotation=unreal.MathLibrary.find_look_at_rotation(camera,look)
editor.set_level_viewport_camera_info(camera,rotation)
world=editor.get_editor_world()
world_path=world.get_path_name()
for cmd in ['r.EyeAdaptationQuality 0','ShowFlag.Translucency 1','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0']:
    unreal.SystemLibrary.execute_console_command(world,cmd)
world=None
actors.clear_actor_selection_set()
started=time.monotonic()
def tick(delta):
    if not unreal.SystemLibrary.is_valid(marker) or editor.get_editor_world().get_path_name()!=world_path:
        unreal.unregister_slate_post_tick_callback(unreal._soul_target_review_tick)
        unreal._soul_target_review_tick=None
        return
    age=(time.monotonic()-started)%6.5
    marker.set_is_temporarily_hidden_in_editor(age>=VISIBLE_SECONDS)
    position,view=editor.get_level_viewport_camera_info()
    # Preserve the same UV handedness as the accepted front-facing material plane.
    right=unreal.MathLibrary.get_right_vector(view)*-1
    up=unreal.MathLibrary.get_up_vector(view)
    marker.set_actor_rotation(unreal.MathLibrary.make_rot_from_xy(right,up),False)
tick(0)
levels.save_current_level()
unreal._soul_target_review_tick=unreal.register_slate_post_tick_callback(tick)
(Path(__file__).resolve().parents[1]/'tmp/soul-marker-placement.json').write_text(json.dumps({'level':LEVEL,'clearanceCm':CLEARANCE,'planeSizeCm':SIZE,'visibleSeconds':VISIBLE_SECONDS,'targetTopZ':top,'markerCenterZ':top+CLEARANCE+bottom_extent,'editorOnly':True,'gameplayIntegrated':False},indent=2))
unreal.log('SOUL_MARKER_PLACEMENT_READY: local editor preview only, 5 seconds visible / 1.5 seconds hidden')
