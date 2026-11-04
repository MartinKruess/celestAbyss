"""Visual-only collection workshop: 25 authored hits, return wisps and glow tiers.

No server RPCs or skill state are invoked. Counters are preview cues only.
"""
import runpy,time,math,json
from pathlib import Path
import unreal
ROOT=Path(__file__).resolve().parents[1]
handle=getattr(unreal,'_soul_collection_tick',None)
if handle:unreal.unregister_slate_post_tick_callback(handle);unreal._soul_collection_tick=None
runpy.run_path(str(ROOT/'unreal/BuildSoulReservoirMaterial.py'))
runpy.run_path(str(ROOT/'unreal/BuildSoulReturnCloud.py'))
b=runpy.run_path(str(ROOT/'unreal/PreviewSoulArrow.py'))
unreal.unregister_slate_post_tick_callback(unreal._soul_arrow_review_tick)
unreal._soul_arrow_review_tick=None;unreal._soul_arrow_review_tick_fn=None
editor=b['editor'];actors=b['actors'];levels=b['levels'];spawn=b['spawn'];mesh=b['mesh']
crossbow=b['crossbow'];arrow=b['arrow'];marker=b['marker'];parts=b['parts'];target=b['target']
for a in b['cards']:a.set_is_temporarily_hidden_in_editor(True)
shooter=spawn(unreal.SkeletalMeshActor,(-190,0,0),'Collector - visual preview only')
skin=unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
fire=unreal.load_asset('/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Fire_Soft')
if not fire:raise RuntimeError('Accepted crossbow clip missing')
shooter.skeletal_mesh_component.set_skeletal_mesh_asset(skin)
shooter.skeletal_mesh_component.set_editor_property('disable_post_process_blueprint',True)
shooter.set_actor_rotation(unreal.Rotator(pitch=0,yaw=180,roll=0),False)
overlay=spawn(unreal.SkeletalMeshActor,(-190,0,0),'Collected soul glow - separate additive overlay')
overlay.set_actor_rotation(unreal.Rotator(pitch=0,yaw=180,roll=0),False)
overlay.skeletal_mesh_component.set_skeletal_mesh_asset(skin)
overlay.skeletal_mesh_component.set_editor_property('disable_post_process_blueprint',True)
overlay.skeletal_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
overlay.skeletal_mesh_component.set_editor_property('cast_shadow',False)
glow=overlay.skeletal_mesh_component.create_dynamic_material_instance(0,unreal.load_asset('/Game/Combat/VFX/Souls/M_SoulReservoirGlow'))
glow.set_vector_parameter_value('Origin',unreal.LinearColor(-190,0,0,1))
glow.set_scalar_parameter_value('Glow',0.)
for i in range(overlay.skeletal_mesh_component.get_num_materials()):overlay.skeletal_mesh_component.set_material(i,glow)
souls=[]
for i in range(25):
    a=mesh((0,0,130),'/Engine/BasicShapes/Plane','Returning soul pool '+str(i),(.55,.42,1))
    soul_mat=a.static_mesh_component.create_dynamic_material_instance(0,unreal.load_asset('/Game/Combat/VFX/Souls/M_SoulReturnCloud'))
    soul_mat.set_scalar_parameter_value('Seed',i*.173)
    soul_mat.set_scalar_parameter_value('Opacity',.85)
    a.static_mesh_component.set_editor_property('cast_shadow',False);souls.append(a)
text=spawn(unreal.TextRenderActor,(-190,0,85),'Soul counter - workshop annotation')
text.text_render.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
text.text_render.set_world_size(9)
text.text_render.set_text_render_color(unreal.Color(r=55,g=255,b=186,a=255))
dock=unreal.Transform(location=unreal.Vector(-16.8161478858,-2.16156666848,5.60600608405),rotation=unreal.Rotator(pitch=-11.579595176,yaw=177.303011525,roll=9.99604880277))
START=.9;STEP=.2;FLIGHT=.08;RETURN=1.7;PERIOD=10.8
state={'time':0.,'last':time.monotonic(),'glow':0.,'count':-1,'loaded':None}
unreal._soul_collection_state=state
world_path=editor.get_editor_world().get_path_name()
def tier(count):return 0 if count<5 else 1 if count<10 else 2 if count<15 else 3 if count<20 else 4
def tick(delta):
    if not unreal.SystemLibrary.is_valid(shooter) or editor.get_editor_world().get_path_name()!=world_path:
        unreal.unregister_slate_post_tick_callback(unreal._soul_collection_tick);unreal._soul_collection_tick=None;return
    now=time.monotonic();dt=min(now-state['last'],.1);state['last']=now;state['time']+=dt
    age=state.get('freeze',state['time']%PERIOD)
    collecting=START<=age<START+5
    phase=(age-START)%STEP
    pose_time=0. # Match the runtime release pose; approved source clip is unchanged.
    for component in [shooter.skeletal_mesh_component,overlay.skeletal_mesh_component]:
        unreal.CelestBreathingEditorLibrary.preview_animation_pose(component,fire,pose_time)
    hand=shooter.skeletal_mesh_component.get_socket_transform('hand_r',unreal.RelativeTransformSpace.RTS_WORLD)
    crossbow.set_actor_transform(unreal.MathLibrary.compose_transforms(dock,hand),False,False)
    # Derive facing from the actual weapon axis, including the authored root pose.
    axis=crossbow.muzzle.get_world_location()-crossbow.bolt_rest.get_world_location()
    goal=unreal.Vector(250,0,115)-crossbow.muzzle.get_world_location()
    correction=math.degrees(math.atan2(goal.y,goal.x)-math.atan2(axis.y,axis.x))
    facing=shooter.get_actor_rotation();facing.yaw+=correction
    for actor in [shooter,overlay]:
        actor.set_actor_rotation(facing,False)
        unreal.CelestBreathingEditorLibrary.preview_animation_pose(actor.skeletal_mesh_component,fire,pose_time)
    hand=shooter.skeletal_mesh_component.get_socket_transform('hand_r',unreal.RelativeTransformSpace.RTS_WORLD)
    crossbow.set_actor_transform(unreal.MathLibrary.compose_transforms(dock,hand),False,False)
    tip_start=crossbow.muzzle.get_world_location()
    destination=unreal.Vector(250,0,115)
    shot_index=int((age-START)/STEP) if age>=START else -1
    shot_end=START+(shot_index+1)*STEP
    flying=0<=shot_index<25 and shot_end-FLIGHT<=age<shot_end
    loaded=collecting and not flying
    if loaded!=state['loaded']:
        crossbow.set_editor_property('loaded',loaded);crossbow.set_draw_amount(1. if loaded else 0.);state['loaded']=loaded
    parts['Bowstring'].set_material(0,b['string_mat'] if collecting else b['string_original'])
    for name in ['LoadedBolt','BoltHead']:parts[name].set_material(0,b['arrow_mat'])
    arrow.set_is_temporarily_hidden_in_editor(not flying)
    direction=(destination-tip_start).normal()
    u=max(0.,min(1.,(age-shot_end+FLIGHT)/FLIGHT))
    arrow.set_actor_location(tip_start+(destination-tip_start)*u-direction*52,False,False)
    arrow.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(tip_start,destination),False)
    count=max(0,min(25,int((age-START)/STEP+1e-6)))
    if age>9.3:count=0
    target_glow=[0.,.18,.38,.68,1.][tier(count)]
    state['glow']+=(target_glow-state['glow'])*(1-math.exp(-dt/0.18))
    glow.set_scalar_parameter_value('Glow',state['glow'])
    overlay.set_is_temporarily_hidden_in_editor(state['glow']<.001)
    if state['count']!=count:
        text.text_render.set_text(str(count)+' / 25')
        state['count']=count
    camera,view=editor.get_level_viewport_camera_info()
    text.set_actor_location(shooter.get_actor_location()+unreal.MathLibrary.get_right_vector(view)*38+unreal.Vector(0,0,85),False,False)
    billboard=unreal.MathLibrary.make_rot_from_xy(unreal.MathLibrary.get_right_vector(view)*-1,unreal.MathLibrary.get_up_vector(view))
    marker.set_is_temporarily_hidden_in_editor(not collecting)
    marker.set_actor_rotation(billboard,False)
    text.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(text.get_actor_location(),camera),False)
    active=[]
    for i in range(25):
        wave,member=divmod(i,5)
        born=START+.4+wave*.85+member*.10
        duration=RETURN+member*.07
        if born<=age<born+duration:active.append((i,(age-born)/duration))
    chest=shooter.get_actor_location()+unreal.Vector(0,0,112)
    for j,a in enumerate(souls):
        a.set_is_temporarily_hidden_in_editor(j>=len(active))
        if j>=len(active):continue
        i,u=active[j];member=i%5
        # Hover out of the torso, spread into a loose school, then gather inward.
        def flight(v):
            smooth=v*v*(3-2*v)
            arc=math.sin(math.pi*v)
            point=destination+(chest-destination)*smooth
            return point+unreal.Vector(0,arc*((member-2)*19+12*math.sin(v*4+i)),arc*(32+(member%3)*19))
        point=flight(u)
        tangent=flight(min(1.,u+.01))-flight(max(0.,u-.01))
        right=unreal.MathLibrary.get_right_vector(view)*-1
        up=unreal.MathLibrary.get_up_vector(view)
        angle=math.atan2(tangent.x*up.x+tangent.y*up.y+tangent.z*up.z,tangent.x*right.x+tangent.y*right.y+tangent.z*right.z)
        x=right*math.cos(angle)+up*math.sin(angle)
        y=up*math.cos(angle)-right*math.sin(angle)
        a.set_actor_location(point,False,False)
        a.set_actor_rotation(unreal.MathLibrary.make_rot_from_xy(x,y),False)
        size=max(.01,(.85+.18*math.sin(i*2.4))*min(1.,u/.14,(1-u)/.18))
        a.set_actor_scale3d(unreal.Vector(.55*size,.42*size,1))
    if age<.15:state['glow']=0.
tick(0)
camera=unreal.Vector(0,650,285);look=unreal.Vector(20,0,125)
editor.set_level_viewport_camera_info(camera,unreal.MathLibrary.find_look_at_rotation(camera,look))
levels.save_current_level()
unreal._soul_collection_tick=unreal.register_slate_post_tick_callback(tick)
(ROOT/'tmp/soul-collection-preview.json').write_text(json.dumps({'editorOnly':True,'gameplayIntegrated':False,'maximum':25,'shotInterval':STEP,'returnSeconds':RETURN,'visualWaves':5,'wispsPerWave':5,'tiers':[[0,4,0],[5,9,.18],[10,14,.38],[15,19,.68],[20,25,1]],'poolCapacity':25,'originalMaterialsPreserved':True},indent=2))
unreal.log('SOUL_COLLECTION_REVIEW_READY - visual preview only, no combat state')
