"""Three looping side-by-side-in-height reference effects, no gameplay/session."""
import time
from pathlib import Path
import unreal
ROOT=Path(__file__).resolve().parents[1]
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not levels.new_level('/Game/Combat/Previews/L_ArrowStyles_'+str(time.time_ns())):raise RuntimeError('Cannot create review level')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world=editor.get_editor_world()
cls=unreal.load_class(None,'/Script/CelestFrontendApi.CelestArrowSkillVisual')
def spawn(actor_class,position):
    a=actors.spawn_actor_from_class(actor_class,position)
    a.set_actor_location(position,False,False)
    return a
def mesh(position,path,scale=unreal.Vector(1,1,1)):
    a=spawn(unreal.StaticMeshActor,position);a.static_mesh_component.set_static_mesh(unreal.load_asset(path))
    a.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE);a.set_actor_scale3d(scale)
    return a
floor=mesh(unreal.Vector(0,0,0),'/Engine/BasicShapes/Plane',unreal.Vector(20,20,1))
light=spawn(unreal.DirectionalLight,unreal.Vector(0,0,650));light.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
light.light_component.set_editor_property('intensity',4.)
light.set_actor_rotation(unreal.Rotator(pitch=-40,yaw=-30,roll=0),False)
sky=spawn(unreal.SkyLight,unreal.Vector(0,0,650));sky.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
sky.light_component.set_editor_property('intensity',.4)
rows=[]
for style,title,z in [(1,'PRAEZISIONSSCHUSS',440),(2,'SCHOCKSCHUSS',280),(3,'VERSTAERKTER PFEIL',120)]:
    wall=mesh(unreal.Vector(360,0,z),'/Engine/BasicShapes/Cube',unreal.Vector(.2,2,1.1))
    arrow=mesh(unreal.Vector(-400,0,z),'/Game/Combat/Projectiles/Arrow/Atlas/SM_Arrow_Atlas')
    tip=mesh(unreal.Vector(-320,0,z),'/Engine/BasicShapes/Cube');tip.static_mesh_component.set_visibility(False)
    tip.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    text=spawn(unreal.TextRenderActor,unreal.Vector(-280,0,z+43));text.set_actor_rotation(unreal.Rotator(yaw=-90),False)
    tc=text.get_component_by_class(unreal.TextRenderComponent);tc.set_text(title);tc.set_world_size(13)
    fx=spawn(cls,unreal.Vector(-320,0,z));fx.follow_projectile(tip,style)
    rows.append({'style':style,'z':z,'wall':wall,'arrow':arrow,'tip':tip,'fx':fx,'impact':None})
unreal._celest_arrow_style_review={'rows':rows,'phase':0.,'burst':False,'flight_shot':False,'impact_shot':False}
for command in ['r.EyeAdaptationQuality 0','r.ScreenPercentage 100','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0']:
    unreal.SystemLibrary.execute_console_command(world,command)
editor.set_level_viewport_camera_info(unreal.Vector(30,-620,315),unreal.Rotator(pitch=-3,yaw=90))
actors.clear_actor_selection_set()
def tick(delta):
    s=unreal._celest_arrow_style_review;dt=min(delta,.05);s['phase']+=dt;p=s['phase']
    if not s['flight_shot']:editor.set_level_viewport_camera_info(unreal.Vector(30,-620,315),unreal.Rotator(pitch=-3,yaw=90))
    for r in rows:
        if p<1.4:
            x=-320+670*p/1.4
            r['tip'].set_actor_location(unreal.Vector(x,0,r['z']),False,False)
            r['arrow'].set_actor_location(unreal.Vector(x-80,0,r['z']),False,False)
        elif not s['burst']:
            r['arrow'].set_actor_location(unreal.Vector(275,0,r['z']),False,False);r['fx'].stop_flight()
            impact=spawn(cls,unreal.Vector(350,0,r['z']))
            impact.burst_at_surface(unreal.Vector(350,0,r['z']),unreal.Vector(-1,0,0),r['wall'].static_mesh_component,r['style'])
            r['impact']=impact
        if unreal.SystemLibrary.is_valid(r['fx']):r['fx'].advance_visual(dt)
        if r['impact'] and unreal.SystemLibrary.is_valid(r['impact']):r['impact'].advance_visual(dt)
    if p>=1.4:s['burst']=True
    if not s['flight_shot'] and .7<p<.8:
        unreal.AutomationLibrary.take_high_res_screenshot(1600,1000,str(ROOT/'tmp/arrow-styles-flight.png'));s['flight_shot']=True
    if not s['impact_shot'] and 1.47<p<1.55:
        unreal.AutomationLibrary.take_high_res_screenshot(1600,1000,str(ROOT/'tmp/arrow-styles-impact.png'));s['impact_shot']=True
    if p>2.7:
        for r in rows:
            if unreal.SystemLibrary.is_valid(r['fx']):actors.destroy_actor(r['fx'])
            if r['impact'] and unreal.SystemLibrary.is_valid(r['impact']):actors.destroy_actor(r['impact'])
            r['impact']=None;r['fx']=spawn(cls,unreal.Vector(-320,0,r['z']));r['fx'].follow_projectile(r['tip'],r['style'])
        s['phase']=0.;s['burst']=False
unreal._celest_arrow_style_review_tick=unreal.register_slate_post_tick_callback(tick)
unreal.log('[CelestArrowStyles] Three-effect looping review ready')
