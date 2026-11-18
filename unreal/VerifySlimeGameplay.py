"""Normal development login plus a bounded, read-only replicated Slime snapshot.

Optional -SlimeWalkToArena supplies ordinary predicted movement input. No combat
RPC is called from Editor Python (its forced local callspace would bypass it).
"""
from pathlib import Path
import json
import runpy
import time
import unreal as u

ROOT=Path(__file__).resolve().parents[1]
if u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world() is None:
    runpy.run_path(str(ROOT/'unreal/DevelopmentEntry.py'))
started=time.monotonic()
state={'handle':None,'ready_at':None,'samples':[]}
output=ROOT/'tmp/slime-gameplay-check.json'

def finish(error=None):
    u.unregister_slate_post_tick_callback(state['handle'])
    output.write_text(json.dumps({'error':error,**{k:v for k,v in state.items() if k!='handle'}},indent=2),encoding='utf-8')
    (u.log_error if error else u.log)('SLIME_GAMEPLAY_CHECK '+(error or 'normal character and replicated slime verified'))

def tick(delta):
    try:
        age=time.monotonic()-started
        if age>180:
            finish('Timed out waiting for normal admission');return
        world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
        pawn=u.GameplayStatics.get_player_character(world,0) if world else None
        if not pawn:return
        player=pawn.get_editor_property('player_state')
        if not player or not player.get_editor_property('character_loaded'):return
        if not player.get_editor_property('stats').values or not player.get_editor_property('skills'):return
        monsters=u.GameplayStatics.get_all_actors_of_class(world,u.load_class(None,'/Script/CelestFrontendApi.CelestDevMonster'))
        slimes=[m for m in monsters if m.get_class().get_name()=='CelestDevSlime']
        if len(monsters)!=3 or len(slimes)!=1:return
        slime=slimes[0]
        if slime.get_editor_property('level')!=65 or slime.get_editor_property('max_health')!=2702:return
        if state['ready_at'] is None:
            state['ready_at']=time.monotonic()
            state['character']={'name':player.get_editor_property('character').character_name,
                'level':player.get_editor_property('progress').level,
                'health':player.get_editor_property('health').maximum,
                'stats':len(player.get_editor_property('stats').values),
                'skills':len(player.get_editor_property('skills'))}
            inventory=player.get_editor_property('progress').inventory
            state['slimeCardInAdmission']=any(item.key=='pet-card-world-blue-slime' for item in inventory.definitions)
            state['bindingStones']=sum(item.amount for item in inventory.entries if item.definition_id=='binding-stone-common')
            state['monsters']=[{'class':m.get_class().get_name(),'level':m.get_editor_property('level'),
                'maxHealth':m.get_editor_property('max_health'),'position':list(m.get_actor_location().to_tuple())} for m in monsters]
            state['slimeMesh']=slime.get_editor_property('slime_body').get_editor_property('static_mesh').get_path_name()
            u.log('SLIME_GAMEPLAY_READY '+json.dumps(state['character']))
        elapsed=time.monotonic()-state['ready_at']
        location=pawn.get_actor_location()
        walk='-SlimeWalkToArena' in u.SystemLibrary.get_command_line()
        if walk and elapsed<35:
            goal=u.Vector(3800,-1250,location.z)
            direction=goal-location
            distance=(direction.x**2+direction.y**2)**.5
            if distance>30:pawn.add_movement_input(u.Vector(direction.x/distance,direction.y/distance,0),1.,False)
        if len(state['samples'])==0 or elapsed-state['samples'][-1]['second']>=1:
            state['samples'].append({'second':elapsed,'playerPosition':list(location.to_tuple()),
                'slimeHealth':slime.get_editor_property('health'),
                'attackStartedAt':slime.get_editor_property('attack_started_at')})
        if elapsed>(38 if walk else 5):
            if walk:
                pc=u.GameplayStatics.get_player_controller(world,0)
                direction=slime.get_actor_location()-location
                pc.set_control_rotation(u.Rotator(-12,u.MathLibrary.find_look_at_rotation(location,location+direction).yaw,0))
            finish()
    except Exception as error:finish(str(error))

state['handle']=u.register_slate_post_tick_callback(tick)
