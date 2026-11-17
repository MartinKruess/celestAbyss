"""Isolated, looping visual review. Does not connect to backend or enter a character."""
import math,time
from pathlib import Path
import unreal
ROOT=Path(__file__).resolve().parents[1]
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not level.new_level('/Game/Combat/Previews/L_FireArrow_Test_'+str(time.time_ns())):
    raise RuntimeError('Cannot create isolated preview level')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
floor=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(0,0,0))
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_location(unreal.Vector(0,0,0),False,False)
floor.set_actor_scale3d(unreal.Vector(20,20,1));floor.set_actor_label('Preview floor')
wall=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(360,0,130))
wall.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'))
wall.set_actor_location(unreal.Vector(360,0,130),False,False)
wall.set_actor_scale3d(unreal.Vector(.2,2.5,2.6));wall.set_actor_label('Preview impact surface')
light=actors.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,400),unreal.Rotator(-40,-30,0))
light.light_component.set_editor_property('intensity',3.)
light.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
light.set_actor_rotation(unreal.Rotator(pitch=-40,yaw=-30,roll=0),False)
sky=actors.spawn_actor_from_class(unreal.SkyLight,unreal.Vector(0,0,400))
sky.light_component.set_editor_property('intensity',.4)
sky.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
arrow=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(-200,0,130))
arrow.static_mesh_component.set_static_mesh(unreal.load_asset('/Game/Combat/Projectiles/Arrow/Atlas/SM_Arrow_Atlas'))
arrow.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
arrow.set_actor_label('Fire arrow preview - no gameplay')
cls=unreal.load_class(None,'/Script/CelestFrontendApi.CelestFireArrowVisual')
fx=actors.spawn_actor_from_class(cls,unreal.Vector(-120,0,130))
fx.follow_projectile(arrow)
unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(unreal.Vector(100,-510,310),unreal.Rotator(-19,90,0))
for command in ['r.EyeAdaptationQuality 0','r.ScreenPercentage 100','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0']:
    unreal.SystemLibrary.execute_console_command(world,command)
actors.clear_actor_selection_set()
unreal._celest_fire_review={'arrow':arrow,'fx':fx,'phase':0.,'burst':False,'shots':0,'last':time.monotonic()}
def tick(delta):
    s=unreal._celest_fire_review
    dt=min(delta,.05);s['phase']+=dt
    p=s['phase']
    if s['shots']==0:
        unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(unreal.Vector(100,-510,310),unreal.Rotator(pitch=-19,yaw=90,roll=0))
    if p<1.3:
        tip=-350+700*p/1.3
        arrow.set_actor_location(unreal.Vector(tip-80,0,130),False,False)
        # Follow a tip proxy, since the decorative mesh has a tail pivot.
        s['tip'].set_actor_location(unreal.Vector(tip,0,130),False,False)
    elif not s['burst']:
        arrow.set_actor_location(unreal.Vector(275,0,130),False,False)
        s['fx'].stop_flight()
        impact=actors.spawn_actor_from_class(cls,unreal.Vector(350,0,130))
        impact.burst_at_surface(unreal.Vector(350,0,130),unreal.Vector(-1,0,0))
        s['impact']=impact;s['burst']=True
    if unreal.SystemLibrary.is_valid(s['fx']):s['fx'].advance_visual(dt)
    if s.get('impact') and unreal.SystemLibrary.is_valid(s['impact']):s['impact'].advance_visual(dt)
    if s['shots']==0 and .62<p<.72:
        unreal.AutomationLibrary.take_high_res_screenshot(1280,720,str(ROOT/'tmp/fire-arrow-flight.png'))
        s['shots']=1
    if s['shots']==1 and 1.38<p<1.48:
        unreal.AutomationLibrary.take_high_res_screenshot(1280,720,str(ROOT/'tmp/fire-arrow-impact.png'))
        s['shots']=2
    if p>2.7:
        if unreal.SystemLibrary.is_valid(s['fx']):actors.destroy_actor(s['fx'])
        if s.get('impact') and unreal.SystemLibrary.is_valid(s['impact']):actors.destroy_actor(s['impact'])
        s['phase']=0.;s['burst']=False;s['impact']=None
        s['fx']=actors.spawn_actor_from_class(cls,unreal.Vector(-350,0,130));s['fx'].follow_projectile(s['tip'])
tip=actors.spawn_actor_from_class(unreal.Actor,unreal.Vector(-350,0,130))
# An Actor without a root cannot move; the invisible cube proxy supplies a transform.
actors.destroy_actor(tip)
tip=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(-350,0,130))
tip.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'))
tip.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
tip.static_mesh_component.set_visibility(False)
unreal._celest_fire_review['tip']=tip;fx.follow_projectile(tip)
unreal._celest_fire_review_tick=unreal.register_slate_post_tick_callback(tick)
unreal.log('[CelestFireArrow] Isolated looping review ready')

