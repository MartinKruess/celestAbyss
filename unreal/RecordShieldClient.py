"""Read-only short client trajectory capture for a manually triggered charge."""
import json,time
from pathlib import Path
import unreal
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world();assert world
characters=unreal.GameplayStatics.get_all_actors_of_class(world,unreal.Character)
actor=next(c for c in characters if c.is_locally_controlled())
state={'at':time.monotonic(),'last':0,'rows':[]}
def tick(delta):
    elapsed=time.monotonic()-state['at']
    if elapsed-state['last']>=.04:
        p=actor.get_actor_location();v=actor.get_velocity();instance=actor.mesh.get_anim_instance()
        montage=instance.get_current_active_montage() if instance else None
        state['rows'].append({'t':elapsed,'position':[p.x,p.y,p.z],'velocity':[v.x,v.y,v.z],'montage':montage.get_name() if montage else None,'montageTime':instance.montage_get_position(montage) if montage else None})
        state['last']=elapsed
    if elapsed>=10:
        unreal.unregister_slate_post_tick_callback(unreal._shield_client_record)
        Path('D:/Projects/celestAbyss/tmp/shield-storm/client-trajectory-before.json').write_text(json.dumps(state['rows'],indent=2))
        unreal.log('[ShieldCharge] Client trajectory captured without changing gameplay state.')
unreal._shield_client_record=unreal.register_slate_post_tick_callback(tick)
