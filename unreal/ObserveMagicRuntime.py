"""Read-only, bounded observation. Fire using the real T key; no Python RPC calls."""
import unreal,time,json,math
from pathlib import Path

def observe():
    world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pc=unreal.GameplayStatics.get_player_controller(world,0)
    pawn=unreal.GameplayStatics.get_player_character(world,0);mesh=pawn.get_component_by_class(unreal.SkeletalMeshComponent)
    targets=unreal.GameplayStatics.get_all_actors_of_class(world,unreal.load_class(None,'/Script/CelestFrontendApi.CelestTrainingTarget'))
    projectile_class=unreal.load_class(None,'/Script/CelestFrontendApi.CelestMagicProjectile')
    nearest=min(targets,key=lambda target:(target.get_actor_location()-pawn.get_actor_location()).length())
    aim=nearest.get_actor_location()-pawn.get_actor_location()
    pc.set_control_rotation(unreal.Rotator(pitch=-10,yaw=math.degrees(math.atan2(aim.y,aim.x))-90,roll=0))
    report={'pawn_location':list(pawn.get_actor_location().to_tuple()),'target_locations':[list(t.get_actor_location().to_tuple()) for t in targets],'samples':[]}
    output=Path('D:/Projects/celestAbyss/tmp/magic-runtime-observation.json')
    output.write_text(json.dumps(report,indent=2))
    started=time.monotonic();control={'handle':None,'last':-1}
    def tick(delta):
        try:
            age=time.monotonic()-started
            if age-control['last']>=.03:
                control['last']=age
                balls=unreal.GameplayStatics.get_all_actors_of_class(world,projectile_class)
                hand=mesh.get_socket_transform('hand_r',unreal.RelativeTransformSpace.RTS_WORLD)
                fingers=unreal.MathLibrary.transform_direction(hand,unreal.Vector(-1,0,0))
                forearm=mesh.get_socket_location('hand_r')-mesh.get_socket_location('lowerarm_r')
                cosine=sum(a*b for a,b in zip(fingers.to_tuple(),forearm.to_tuple()))/(fingers.length()*forearm.length())
                bend=math.degrees(math.acos(max(-1,min(1,cosine))))
                orb=next(c for c in pawn.get_components_by_class(unreal.StaticMeshComponent) if c.get_name()=='MagicChargeOrb')
                report['samples'].append({'time':age,'hand':list(mesh.get_socket_location('hand_r').to_tuple()),'left_hand':list(mesh.get_socket_location('hand_l').to_tuple()),'orb':list(orb.get_world_location().to_tuple()),'orb_socket':str(orb.get_attach_socket_name()),'wrist_bend_degrees':bend,'palm_normal':list(unreal.MathLibrary.transform_direction(hand,unreal.Vector(0,1,0)).to_tuple()),'montage':mesh.get_anim_instance().is_any_montage_playing(),'projectile_ids':[b.get_name() for b in balls],'projectiles':[list(b.get_actor_location().to_tuple()) for b in balls]})
            if age>=18:
                unreal.unregister_slate_post_tick_callback(control['handle'])
                report['target_readouts']=[str(t.get_component_by_class(unreal.TextRenderComponent).get_editor_property('Text')) for t in targets]
                output.write_text(json.dumps(report,indent=2));unreal.log('[CelestMagicCheck] Observation complete; callback removed.')
        except Exception as error:
            unreal.unregister_slate_post_tick_callback(control['handle'])
            report['error']=str(error);output.write_text(json.dumps(report,indent=2));unreal.log_error('[CelestMagicCheck] Stopped: '+str(error))
    control['handle']=unreal.register_slate_post_tick_callback(tick)
    unreal.log('[CelestMagicCheck] Read-only observation started.')

observe()
