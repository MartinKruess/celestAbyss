"""Slow diagnostic release review: compact cast, unroll, then full flight."""
from pathlib import Path
import runpy
import unreal
ROOT=Path(__file__).resolve().parents[1]
ctx=runpy.run_path(str(ROOT/'unreal/PreviewArrowSkillEffects.py'))
unreal.unregister_slate_post_tick_callback(unreal._celest_arrow_style_review_tick)
actors=ctx['actors'];rows=ctx['rows'];spawn=ctx['spawn'];mesh=ctx['mesh'];cls=ctx['cls']
for r in rows:
    actors.destroy_actor(r['fx']);r['fx']=None
    r['caster']=mesh(unreal.Vector(-365,0,r['z']-25),'/Engine/BasicShapes/Cube',unreal.Vector(.84,.6,1.3))
    r['arrow'].static_mesh_component.set_visibility(False)
    r['charge']=spawn(cls,unreal.Vector(-320,0,r['z']));r['charge'].follow_cast(r['caster'],r['style'])
s={'phase':0.,'fired':False,'burst':False,'shots':set()}
def flight(r):
    # Non-gameplay proxy: FollowProjectile's default plane is 80 cm behind its
    # initial tip. Game arrows instead supply their replicated release plane.
    r['tip'].set_actor_location(unreal.Vector(-240,0,r['z']),False,False)
    f=spawn(cls,unreal.Vector(-320,0,r['z']));f.follow_projectile(r['tip'],r['style'])
    r['tip'].set_actor_location(unreal.Vector(-320,0,r['z']),False,False)
    return f
def valid(a):return a is not None and unreal.SystemLibrary.is_valid(a)
def tick(delta):
    dt=min(delta,.05);s['phase']+=dt;p=s['phase']
    for r in rows:
        if p<.3:
            r['arrow'].static_mesh_component.set_visibility(False)
        elif p<1.7:
            if not s['fired']:
                r['charge'].stop_flight();r['fx']=flight(r)
            x=-320+670*(p-.3)/1.4;length=min(80,max(0,x+320))
            r['tip'].set_actor_location(unreal.Vector(x,0,r['z']),False,False)
            r['arrow'].set_actor_location(unreal.Vector(x-length,0,r['z']),False,False)
            r['arrow'].set_actor_scale3d(unreal.Vector(max(.0001,length/80),1,1))
            r['arrow'].static_mesh_component.set_visibility(length>.1)
        elif not s['burst']:
            r['arrow'].set_actor_scale3d(unreal.Vector(1,1,1));r['arrow'].set_actor_location(unreal.Vector(275,0,r['z']),False,False)
            r['fx'].stop_flight();r['impact']=spawn(cls,unreal.Vector(350,0,r['z']))
            r['impact'].burst_at_surface(unreal.Vector(350,0,r['z']),unreal.Vector(-1,0,0),r['wall'].static_mesh_component,r['style'])
        for key in ['charge','fx','impact']:
            if valid(r[key]):r[key].advance_visual(dt)
    if p>=.3:s['fired']=True
    if p>=1.7:s['burst']=True
    for key,low,high in [('charge',.18,.26),('unroll',.34,.42),('full',.95,1.05)]:
        if key not in s['shots'] and low<p<high:
            path=ROOT/('tmp/arrow-release-'+key+'.png')
            if path.exists():s['shots'].add(key)
            else:unreal.AutomationLibrary.take_high_res_screenshot(1600,1000,str(path))
    if p>2.9:
        for r in rows:
            for key in ['charge','fx','impact']:
                if valid(r[key]):actors.destroy_actor(r[key])
                r[key]=None
            r['charge']=spawn(cls,unreal.Vector(-320,0,r['z']));r['charge'].follow_cast(r['caster'],r['style'])
        s['phase']=0.;s['fired']=False;s['burst']=False
unreal._celest_arrow_release_review=unreal.register_slate_post_tick_callback(tick)
unreal.log('[CelestArrowRelease] Compact cast and unfolding release review ready')
