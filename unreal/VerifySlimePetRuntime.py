"""Normal local admission; verify received pet presentation and leave control to the player.

Uses DevelopmentEntry's opt-in local test account settings. Never changes pet records.
"""
import json,runpy,time,os
from pathlib import Path
import unreal as u
ROOT=Path(__file__).resolve().parents[1]
runpy.run_path(str(ROOT/'unreal/DevelopmentEntry.py'))
started=time.monotonic();state={'success':False}

def finish(error=None):
    u.unregister_slate_post_tick_callback(u._slime_runtime_tick)
    if error:state['error']=error
    Path(os.environ.get('CELEST_SLIME_RUNTIME_REPORT',str(ROOT/'output/slime-pet-runtime/live-admission.json'))).write_text(json.dumps(state,indent=2),encoding='utf-8')
    (u.log_error if error else u.log)('SLIME_PET_RUNTIME '+(error or 'normal Dedicated admission and received pet surfaces verified'))

def tick(delta):
    try:
        if time.monotonic()-started>150:finish('Normal admission or visible slime timed out');return
        world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
        if not world:return
        pc=u.GameplayStatics.get_player_controller(world,0)
        flow=u.CelestFrontendFlowSubsystem.get_frontend_flow(world)
        if not pc or not flow or flow.get_step()!=u.CelestFrontendStep.PLAYING:return
        pawn=u.GameplayStatics.get_player_character(world,0);player=pc.get_editor_property('player_state')
        if not pawn or not player or not player.get_editor_property('character_loaded'):return
        hud=next((w for w in u.ObjectIterator(u.CelestCharacterWidget) if w.call_method('IsInViewport') and w.call_method('GetOwningPlayer')==pc),None)
        skills=player.get_editor_property('skills')
        if not hud or not skills or len(skills)!=player.get_editor_property('skill_catalog_count'):return
        pets=u.GameplayStatics.get_all_actors_of_class(world,u.load_class(None,'/Script/CelestFrontendApi.CelestCompanionActor'))
        details=[]
        for pet in pets:
            components={str(c.get_name()):c for c in pet.get_components_by_class(u.StaticMeshComponent)}
            body=components.get('SlimeBody')
            if not body or not body.is_visible():continue
            material=body.get_material(0)
            parent=material.get_editor_property('parent').get_path_name()
            assert parent.startswith('/Game/Creatures/Slimes/Pets/'),parent
            scalar=lambda key:material.call_method('K2_GetScalarParameterValue',args=(key,))
            details.append({'parent':parent,'faceVisible':scalar('FaceVisible'),'faceExpression':scalar('FaceExpression'),
                            'pigments':components['SlimePigments'].get_instance_count(),
                            'air':components['SlimeAir'].get_instance_count(),'progress':scalar('PoisonProgress'),
                            'transitionChroma':scalar('TransitionChroma'),'bodyDensity':scalar('BodyDensity'),
                            'colourCoverageBoost':scalar('ColourCoverageBoost'),'bodyScale':list(body.get_world_scale().to_tuple())})
        if not details or not all(d['faceVisible']==1. for d in details):return
        state.update(success=True,character=player.get_editor_property('character').character_name,
                     level=player.get_editor_property('progress').level,stats=len(player.get_editor_property('stats').values),
                     skills=len(skills),hudInViewport=True,pawnPresent=True,slimes=details)
        finish()
    except Exception as error:finish(str(error))
u._slime_runtime_tick=u.register_slate_post_tick_callback(tick)
