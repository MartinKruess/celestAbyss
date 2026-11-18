"""Read-only normal Dedicated entry and resource replication review.

Uses the existing development login flow. Does not edit pets, inventory or
character progression. Optional -PetCareWalk supplies ordinary movement input.
"""
from pathlib import Path
import json
import runpy
import time
import unreal as u

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'tmp/pet-care-live.json'
started=time.monotonic()
state={'phase':'joining','ready_at':None}
if u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world() is None:
    runpy.run_path(str(ROOT/'unreal/DevelopmentEntry.py'))

def finish(error=None):
    state['error']=error
    OUT.write_text(json.dumps(state,indent=2,ensure_ascii=False),encoding='utf-8')
    u.unregister_slate_post_tick_callback(u._pet_care_review_tick)
    (u.log_error if error else u.log)('PET_CARE_REVIEW '+(error or 'character, HUD, catalog and resources verified'))
    u.get_editor_subsystem(u.LevelEditorSubsystem).editor_request_end_play()
    closing_at=time.monotonic()
    def close_tick(delta):
        world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
        if world is None and time.monotonic()-closing_at>5:
            u.unregister_slate_post_tick_callback(u._pet_care_close_tick)
            state['playSessionClosed']=True
            OUT.write_text(json.dumps(state,indent=2,ensure_ascii=False),encoding='utf-8')
            u.SystemLibrary.quit_editor()
    u._pet_care_close_tick=u.register_slate_post_tick_callback(close_tick)

def tick(delta):
    try:
        if time.monotonic()-started>180:
            finish('Timed out waiting for normal Dedicated entry');return
        world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
        pawn=u.GameplayStatics.get_player_character(world,0) if world else None
        if not pawn:return
        pc=u.GameplayStatics.get_player_controller(world,0)
        player=pawn.get_editor_property('player_state')
        if not player or not player.get_editor_property('character_loaded'):return
        skills=player.get_editor_property('skills')
        stats=player.get_editor_property('stats').values
        if not stats or len(skills)!=player.get_editor_property('skill_catalog_count'):return
        hud=next((w for w in u.ObjectIterator(u.CelestCharacterWidget) if w.call_method('IsInViewport') and w.call_method('GetOwningPlayer')==pc),None)
        if not hud:return
        flow=u.CelestFrontendFlowSubsystem.get_frontend_flow(world)
        if not flow or flow.get_step()!=u.CelestFrontendStep.PLAYING:return
        nodes=u.GameplayStatics.get_all_actors_of_class(world,u.load_class(None,'/Script/CelestFrontendApi.CelestResourceNode'))
        if len(nodes)!=4:return
        inventory=player.get_editor_property('progress').inventory
        keys={i.key for i in inventory.definitions}
        needed={'test-pet-meat','berries','iron-ore','poison-mushroom','healing-herb'}
        if not needed.issubset(keys):return
        stone=next(i for i in inventory.definitions if i.key=='binding-stone-common')
        if stone.name!='Gewöhnlicher Bindungsstein' or not stone.thumbnail.endswith('gewöhnlich.png'):
            raise RuntimeError('Existing item name or icon path was changed unexpectedly')
        if state['ready_at'] is None:
            state['ready_at']=time.monotonic()
            state['character']={'name':player.get_editor_property('character').character_name,'level':player.get_editor_property('progress').level,'stats':len(stats),'skills':len(skills),'hud':True}
            state['resources']=[{'class':n.get_class().get_name(),'position':list(n.get_actor_location().to_tuple())} for n in nodes]
            state['runtimeItems']=sorted(needed)
            state['existingItemNamesAndIcons']=True
        elapsed=time.monotonic()-state['ready_at']
        walk='-PetCareWalk' in u.SystemLibrary.get_command_line()
        if walk and elapsed<30:
            location=pawn.get_actor_location()
            direction=u.Vector(500,-450,location.z)-location
            distance=(direction.x**2+direction.y**2)**.5
            if distance>25:pawn.add_movement_input(u.Vector(direction.x/distance,direction.y/distance,0),1.,False)
        if elapsed>(31 if walk else 3) and state['phase']=='joining':
            if walk:
                location=pawn.get_actor_location()
                pc.set_control_rotation(u.MathLibrary.find_look_at_rotation(location,u.Vector(1300,-450,location.z-40)))
            state['playerPosition']=list(pawn.get_actor_location().to_tuple())
            state['cameraPosition']=list(u.GameplayStatics.get_player_camera_manager(world,0).get_camera_location().to_tuple())
            # Local, temporary occluder hiding for the resource evidence image only.
            # These visibility flags never enter the character save state.
            pawn.set_actor_hidden_in_game(True)
            for pet in u.GameplayStatics.get_all_actors_of_class(world,u.load_class(None,'/Script/CelestFrontendApi.CelestCompanionActor')):
                pet.set_actor_hidden_in_game(True)
            state['phase']='capture';state['capture_at']=time.monotonic()
        if state['phase']=='capture' and time.monotonic()-state['capture_at']>2:
            folder=ROOT/'output/pet-care';folder.mkdir(parents=True,exist_ok=True)
            u.AutomationLibrary.take_high_res_screenshot(1600,900,str(folder/'01-live-resources.png'))
            state['phase']='shot';state['shot_at']=time.monotonic()
        if state['phase']=='shot' and time.monotonic()-state['shot_at']>2:
            finish()
    except Exception as error:finish(str(error))

u._pet_care_review_tick=u.register_slate_post_tick_callback(tick)
