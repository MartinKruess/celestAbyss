"""Check normal admission after the locomotion update, then leave player control."""
from pathlib import Path
import json,runpy,time
import unreal as u
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'output/pet-follow-speed';OUT.mkdir(parents=True,exist_ok=True)
runpy.run_path(str(ROOT/'unreal/DevelopmentEntry.py'))
started=time.monotonic()
def finish(report):
    u.unregister_slate_post_tick_callback(u._pet_follow_entry_tick)
    (OUT/'live-entry.json').write_text(json.dumps(report,indent=2))
    u.log('PET_FOLLOW_ENTRY '+('verified' if report.get('success') else 'timed out'))
def tick(delta):
    if time.monotonic()-started>120:finish({'success':False,'error':'Normal admission timed out'});return
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
    if not world:return
    pc=u.GameplayStatics.get_player_controller(world,0);pawn=u.GameplayStatics.get_player_character(world,0)
    flow=u.CelestFrontendFlowSubsystem.get_frontend_flow(world)
    if not pc or not pawn or not flow or flow.get_step()!=u.CelestFrontendStep.PLAYING:return
    player=pc.get_editor_property('player_state')
    if not player or not player.get_editor_property('character_loaded'):return
    skills=player.get_editor_property('skills')
    if not skills or len(skills)!=player.get_editor_property('skill_catalog_count'):return
    hud=next((w for w in u.ObjectIterator(u.CelestCharacterWidget) if w.call_method('IsInViewport') and w.call_method('GetOwningPlayer')==pc),None)
    if not hud:return
    pets=u.GameplayStatics.get_all_actors_of_class(world,u.load_class(None,'/Script/CelestFrontendApi.CelestCompanionActor'))
    finish({'success':True,'pawnPresent':True,'hudInViewport':True,'skills':len(skills),
            'stats':len(player.get_editor_property('stats').values),'summonedPets':len(pets),
            'followGroundMovementTest':'native regression; live movement remains for player review'})
u._pet_follow_entry_tick=u.register_slate_post_tick_callback(tick)
