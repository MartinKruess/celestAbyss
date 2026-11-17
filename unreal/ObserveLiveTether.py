import unreal,time
w=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
p=unreal.GameplayStatics.get_player_pawn(w,0)
targets=unreal.GameplayStatics.get_all_actors_of_class(w,unreal.CelestCreature)
target=min(targets,key=lambda a:(a.get_actor_location()-p.get_actor_location()).length())

state={'start':time.monotonic(),'samples':0}
def observe(dt,state=state,w=w,u=unreal,clock=time.monotonic):
 elapsed=clock()-state['start']
 if (state['samples']==0 and elapsed>.9) or (state['samples']==1 and elapsed>4.2):
  ropes=u.GameplayStatics.get_all_actors_of_class(w,u.CelestBoundTether)
  u.log('TETHER_LIVE_SAMPLE '+str({'seconds':round(elapsed,2),'ropes':len(ropes),'rope_segments':[sum(c.get_instance_count() for c in r.get_components_by_class(u.InstancedStaticMeshComponent)) for r in ropes]}))
  state['samples']+=1
 if state['samples']>=2:u.unregister_slate_post_tick_callback(u._tether_observe)
unreal._tether_observe=unreal.register_slate_post_tick_callback(observe)
