"""Bounded read-only client observation. Does not change actors or materials."""
import unreal, time, json
from pathlib import Path

report={'samples':[], 'errors':[]}
output=Path('D:/Projects/celestAbyss/tmp/auto-attack-client-inspection.json')
started=time.monotonic()
control={'handle':None,'last':-1}
classes={name:unreal.load_class(None,'/Script/CelestFrontendApi.'+name) for name in ['CelestCharacter','CelestMagicProjectile']}

def value(obj, name):
    try:return str(obj.get_editor_property(name))
    except Exception:return 'unavailable'

def snapshot(delta):
    try:
        now=time.monotonic()-started
        if now-control['last']<.05:return
        control['last']=now
        world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        sample={'time':round(now,3),'world':world.get_name() if world else None,'actors':[]}
        if world:
            for kind,cls in classes.items():
                for actor in unreal.GameplayStatics.get_all_actors_of_class(world,cls):
                    data={'kind':kind,'name':actor.get_name(),'location':list(actor.get_actor_location().to_tuple()),'hidden':value(actor,'hidden'),'components':[]}
                    for component in actor.get_components_by_class(unreal.StaticMeshComponent):
                        material=component.get_material(0)
                        mesh=component.get_editor_property('static_mesh')
                        item={'name':component.get_name(),'visible':component.is_visible(),'location':list(component.get_world_location().to_tuple()),'world_scale':list(component.get_world_scale().to_tuple()),'material':material.get_path_name() if material else None,'mesh':mesh.get_path_name() if mesh else None}
                        for field in ['hidden_in_game','owner_no_see','only_owner_see','render_in_main_pass','bounds_scale','min_draw_distance','ld_max_draw_distance','detail_mode']:
                            item[field]=value(component,field)
                        data['components'].append(item)
                    sample['actors'].append(data)
        report['samples'].append(sample)
        if now>=20:
            unreal.unregister_slate_post_tick_callback(control['handle'])
            output.write_text(json.dumps(report,indent=2))
            unreal.log('[CelestRuntimeInspect] Twenty-second client inspection complete; observer removed.')
    except Exception as error:
        if control['handle'] is not None:unreal.unregister_slate_post_tick_callback(control['handle'])
        report['errors'].append(str(error));output.write_text(json.dumps(report,indent=2))
        unreal.log_error('[CelestRuntimeInspect] '+str(error))

control['handle']=unreal.register_slate_post_tick_callback(snapshot)
unreal.log('[CelestRuntimeInspect] Read-only twenty-second client inspection started.')
