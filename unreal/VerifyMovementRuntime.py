"""Short client-side jump check; reports only movement/test-fixture state."""
import json,time
from pathlib import Path
import unreal
result_path=Path(__file__).parent.parent/'tmp/movement-runtime-check.json'
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
character=unreal.GameplayStatics.get_player_character(world,0)
state=character.get_editor_property('player_state')
pickups=unreal.GameplayStatics.get_all_actors_of_class(world,unreal.load_class(None,'/Script/CelestFrontendApi.CelestWorldPickup'))
report={'pickups':len(pickups),'locations':[list(p.get_actor_location().to_tuple()) for p in pickups],'samples':[]}
started=time.monotonic()
def sample(label):
    stamina=state.get_editor_property('stamina')
    report['samples'].append({'at':label,'stamina':stamina.current*100,'maximum':stamina.maximum*100,'speed':character.character_movement.max_walk_speed,'falling':character.character_movement.is_falling()})
sample('before');character.jump()
def tick(delta):
    age=time.monotonic()-started
    if age>.2: character.stop_jumping()
    if len(report['samples'])==1 and age>.6: sample('after jump')
    if age>5:
        sample('after recovery delay')
        unreal.unregister_slate_post_tick_callback(handle)
        result_path.write_text(json.dumps(report,indent=2))
        unreal.log('[CelestMovementCheck] Runtime report saved.')
handle=unreal.register_slate_post_tick_callback(tick)
