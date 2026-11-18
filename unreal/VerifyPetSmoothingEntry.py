"""Observe real client root/visual motion after normal admission, without moving the player."""
from pathlib import Path
import json,runpy,time
import unreal as u
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'output/pet-smoothing';OUT.mkdir(parents=True,exist_ok=True)
runpy.run_path(str(ROOT/'unreal/DevelopmentEntry.py'))
started=time.monotonic();state={'success':False};previous={};observed_at=None
motion={'rootStepEvents':0,'visualFramesBetweenRootUpdates':0,'largestRootStepCm':0.,'largestVisualStepCm':0.,'visualRootsPresent':0}
def distance(a,b):return ((a.x-b.x)**2+(a.y-b.y)**2+(a.z-b.z)**2)**.5
def finish(error=None):
    u.unregister_slate_post_tick_callback(u._pet_smoothing_entry_tick)
    if error:state['error']=error
    state['motion']=motion
    (OUT/'live-entry.json').write_text(json.dumps(state,indent=2))
    u.log('PET_SMOOTHING_ENTRY '+('verified' if state.get('success') else str(error)))
def tick(delta):
    global observed_at
    try:
        if time.monotonic()-started>120:finish('Normal admission timed out');return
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
        state.update(pawnPresent=True,hudInViewport=True,skills=len(skills),stats=len(player.get_editor_property('stats').values))
        if observed_at is None:observed_at=time.monotonic()
        pets=u.GameplayStatics.get_all_actors_of_class(world,u.load_class(None,'/Script/CelestFrontendApi.CelestCompanionActor'))
        state['summonedPets']=len(pets)
        for pet in pets:
            visual=next((c for c in pet.get_components_by_class(u.SceneComponent) if str(c.get_name())=='PetVisualRoot'),None)
            if not visual:continue
            root=pet.get_actor_location();display=visual.get_world_location();key=pet.get_name()
            now=time.monotonic()
            if key in previous:
                old_root,old_display,at=previous[key]
                rd=distance(root,old_root);vd=distance(display,old_display)
                if now-at<.1 and rd<600:
                    motion['rootStepEvents']+=int(rd>1.)
                    motion['visualFramesBetweenRootUpdates']+=int(rd<.01 and vd>.05)
                    motion['largestRootStepCm']=max(motion['largestRootStepCm'],rd)
                    motion['largestVisualStepCm']=max(motion['largestVisualStepCm'],vd)
            previous[key]=(root,display,now)
        motion['visualRootsPresent']=len(previous)
        if time.monotonic()-observed_at>=6:
            state['success']=True
            state['intermediateMotionObserved']=motion['visualFramesBetweenRootUpdates']>0
            finish()
    except Exception as e:finish(str(e))
u._pet_smoothing_entry_tick=u.register_slate_post_tick_callback(tick)
