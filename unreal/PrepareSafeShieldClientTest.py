"""Walk the existing test character to a non-attacking DPS target, then record.
Uses ordinary movement input; never teleports or edits stats/skills/cooldowns.
"""
import json,time
from pathlib import Path
import unreal
out=Path('D:/Projects/celestAbyss/tmp/shield-storm')
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world();assert world
actor=next(c for c in unreal.GameplayStatics.get_all_actors_of_class(world,unreal.Character) if c.is_locally_controlled())
pc=actor.get_controller();assert pc
targets=[a for a in unreal.GameplayStatics.get_all_actors_of_class(world,unreal.Actor) if a.get_class().get_name()=='CelestTrainingTarget' and a.get_actor_location().x<0]
assert targets,'No safe training target'
target=min(targets,key=lambda a:(a.get_actor_location()-unreal.Vector(-1350,500,80)).length())
state={'at':time.monotonic(),'progress':time.monotonic(),'position':actor.get_actor_location(),'ready':None,'last':0,'rows':[]}
def stop(reason):
    actor.consume_movement_input_vector();actor.get_movement_component().stop_movement_immediately()
    unreal.unregister_slate_post_tick_callback(unreal._safe_shield_test)
    (out/'safe-client-trajectory.json').write_text(json.dumps({'reason':reason,'target':target.get_name(),'rows':state['rows']},indent=2))
def tick(delta):
    now=time.monotonic();p=actor.get_actor_location();t=target.get_actor_location();diff=t-p
    distance=(diff.x*diff.x+diff.y*diff.y)**.5
    if state['ready'] is None:
        if (p-state['position']).length()>5:state.update(position=p,progress=now)
        if distance<=390:
            actor.consume_movement_input_vector();actor.get_movement_component().stop_movement_immediately()
            facing=unreal.MathLibrary.find_look_at_rotation(p,t);pc.set_control_rotation(unreal.Rotator(pitch=-12,yaw=facing.yaw,roll=0))
            state['ready']=now
            (out/'safe-client-ready.json').write_text(json.dumps({'target':target.get_name(),'position':[p.x,p.y,p.z],'targetPosition':[t.x,t.y,t.z]}))
        elif now-state['at']>18 or now-state['progress']>2:stop('Approach blocked or timed out');return
        else:actor.add_movement_input(unreal.Vector(diff.x,diff.y,0).normal(),1)
    if now-state['last']>=.04:
        v=actor.get_velocity();instance=actor.mesh.get_anim_instance();montage=instance.get_current_active_montage() if instance else None
        state['rows'].append({'t':now-state['at'],'position':[p.x,p.y,p.z],'velocity':[v.x,v.y,v.z],'montage':montage.get_name() if montage else None,'montageTime':instance.montage_get_position(montage) if montage else None})
        state['last']=now
    if state['ready'] is not None and now-state['ready']>35:stop('Capture completed')
unreal._safe_shield_test=unreal.register_slate_post_tick_callback(tick)
