"""Independent recovery draft: persistent halo, timed descending spray, two pluses.

Cosmetic isolated-editor preview only. The accepted short-heal family and its
installed runtime implementation remain unchanged.
"""
import math,time
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'unreal/FrontendApiHost').resolve()
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert not editor.get_game_world()
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
all_actors=actors.get_all_level_actors()
recipient=next(a for a in all_actors if a.get_actor_label()=='Unchanged recipient - healing VFX draft')
mesh=recipient.get_component_by_class(unreal.SkeletalMeshComponent)
assert mesh and mesh.get_bone_index('head')>=0,'Recipient requires a head anchor.'
fx=next(a for a in all_actors if a.get_actor_label()=='Recovery draft')
title=next(a for a in all_actors if isinstance(a,unreal.TextRenderActor))
for key in ['_celest_healing_loop','_celest_healing_mist_loop','_celest_recovery_halo_loop']:
    callback=getattr(unreal,key,None)
    if callback:
        try:unreal.unregister_slate_post_tick_callback(callback)
        except Exception:pass
for actor in all_actors:
    if actor.get_actor_label() in ['Healing draft','Divine healing draft','Aurora Kiss draft']:actor.set_is_temporarily_hidden_in_editor(True)
fx.set_is_temporarily_hidden_in_editor(False)
components={c.get_name():c for c in fx.get_components_by_class(unreal.InstancedStaticMeshComponent)}
plane=unreal.load_asset('/Engine/BasicShapes/Plane')
cylinder=unreal.load_asset('/Engine/BasicShapes/Cylinder')
fog=unreal.load_asset('/Game/Combat/Healing/Drafts/M_HealingFog_Draft')
cross=unreal.load_asset('/Game/Combat/Healing/Drafts/M_HealingCross_Draft')
beam=unreal.load_asset('/Game/Combat/SelfBuffs/Drafts/M_SelfBuffBeam')
assert fog and cross and beam
capacities={'Veil':64,'Glow':4,'Spark':128,'Symbol':12}
mids={}
empty=unreal.Transform(location=unreal.Vector(0,0,-1000),scale=unreal.Vector(0,0,0))
for name,comp in components.items():
    comp.clear_instances();comp.set_static_mesh(cylinder if name=='Veil' else plane)
    comp.set_material(0,beam if name=='Veil' else cross if name=='Symbol' else fog)
    mids[name]=comp.create_dynamic_material_instance(0)
    comp.add_instances([empty]*capacities[name],False,False,False)

def smooth(a,b,t):
    x=max(0,min(1,(t-a)/(b-a)));return x*x*(3-2*x)
def pulse(age,duration):
    for i in range(int(duration//3)):
        at=(i+1)*3
        if at-.4<=age<at+.6:return i,age-(at-.4)
    return None,None
def sample(age,duration=15):
    cam,_=editor.get_level_viewport_camera_info()
    origin=recipient.get_actor_location()
    actor_scale=recipient.get_actor_scale3d()
    scale=max(abs(actor_scale.x),abs(actor_scale.y),abs(actor_scale.z))
    head=mesh.get_socket_location('head')-origin
    # Current mannequin: crown approximately 17 cm above the head-bone pivot.
    # Clearance belongs above the visible helmet/crown, not above its bone pivot.
    crown_z=head.z+17*scale
    for part in recipient.get_components_by_class(unreal.PrimitiveComponent):
        if any(word in part.get_name().lower() for word in ['helmet','headgear','headarmor','helm_']):
            bounds_origin,bounds_extent,_=unreal.SystemLibrary.get_component_bounds(part)
            crown_z=max(crown_z,bounds_origin.z+bounds_extent.z-origin.z)
    ring_center=unreal.Vector(head.x,head.y,crown_z+(8+.6)*scale)
    ring_radius=14*scale
    direction=unreal.Vector(cam.x-origin.x,cam.y-origin.y,0).normal()
    right=unreal.Vector(direction.y,-direction.x,0)
    facing=recipient.get_actor_forward_vector()
    back=unreal.Vector(-facing.x,-facing.y,0).normal()
    index,local=pulse(age,duration)
    halo=smooth(0,.15,age)*(1-smooth(duration,duration+.2,age))
    event=0 if index is None else smooth(.20,.26,local)*(1-smooth(.60,.80,local))
    rain=0 if index is None else smooth(0,.08,local)*(1-smooth(.88,1.,local))
    for name,m in mids.items():
        color=(.35,1.,.22) if name=='Veil' else (.32,1.,.22)
        m.set_vector_parameter_value('Tint',unreal.LinearColor(*(v*2 for v in color),1))
        opacity=halo*.7 if name=='Veil' else event*.85 if name=='Symbol' else rain*.65
        m.set_scalar_parameter_value('Fade',opacity);m.set_scalar_parameter_value('Opacity',opacity)
    batches={name:[] for name in components}
    def card(name,p,width,height):
        position=origin+p;n=cam-position
        rot=unreal.MathLibrary.make_rot_from_zx(n,unreal.Vector(-n.y,n.x,0))
        batches[name].append(unreal.Transform(location=position,rotation=rot,scale=unreal.Vector(width/100,height/100,1)))
    # A real horizontal ring, not a camera-facing circle: head-level anchor.
    for j in range(64):
        a=j*math.tau/64;b=(j+1)*math.tau/64
        p=origin+ring_center+unreal.Vector(math.cos(a)*ring_radius,math.sin(a)*ring_radius,0)
        q=origin+ring_center+unreal.Vector(math.cos(b)*ring_radius,math.sin(b)*ring_radius,0)
        d=q-p
        batches['Veil'].append(unreal.Transform(location=(p+q)*.5,rotation=unreal.MathLibrary.make_rot_from_z(d),scale=unreal.Vector(.012*scale,.012*scale,d.length()/100*1.04)))
    if index is not None:
        # The healing front appears progressively lower; individual motes drift
        # only a few centimetres, rather than shooting from halo to hip.
        serial=0
        for layer,count in enumerate([12,10,8,6,4]):
            for k in range(count):
                j=serial;serial+=1
                # Stable per-particle variation: no frame-to-frame jitter and
                # no visible rings or evenly spaced columns around the body.
                h=lambda seed: (math.sin((j+1)*seed+index*7.13)*43758.5453)%1
                emitted=layer*.075+h(12.9898)*.075
                age_particle=local-emitted
                life=.55+(k%3)*.025
                if age_particle<0 or age_particle>life:continue
                u=age_particle/life
                z_start=ring_center.z-(.8+layer*22+(h(39.346)-.5)*21)*scale
                z_start=min(z_start,ring_center.z-.8*scale)
                a=h(78.233)*math.tau
                r=(10+h(25.719)*17)*scale+math.sin(u*math.pi+j)*1.2*scale
                z=z_start-(4+(k%3))*scale*smooth(0,1,u)
                visibility=smooth(0,.20,u)*(1-smooth(.55,1,u))
                size=(2.6+(k%4)*.35)*math.sqrt(visibility)
                # Some motes sit farther behind the back; they remain genuine
                # world-space particles and can be occluded by the recipient.
                rear=back*((9+h(53.17)*9)*scale if j%5==0 else 0)
                card('Spark',unreal.Vector(ring_center.x+math.cos(a)*r,ring_center.y+math.sin(a)*r,z)+rear,size,size)
        side=-1 if index%2==0 else 1
        # First pulse: hip screen-left / head screen-right; next pulse swaps.
        card('Symbol',right*(side*43)+direction*12+unreal.Vector(0,0,100+local*8),15,15)
        card('Symbol',right*(-side*37)+direction*12+unreal.Vector(0,0,166+local*8),13,13)
    for name,values in batches.items():
        values.extend([empty]*(capacities[name]-len(values)))
        components[name].batch_update_instances_transforms(0,values,True,True,True)
    title.text_render.set_text('WIEDERHERSTELLUNG - HEILIGENSCHEIN / SPRUEHREGEN')
    title.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(title.get_actor_location(),cam),False)

state={'age':0.,'freeze':None,'duration':15.,'speed':1.}
def tick(delta):
    state['age']+=min(delta,.1)*state['speed']
    age=state['freeze'] if state['freeze'] is not None else state['age']%(state['duration']+1)
    sample(age,state['duration'])
unreal._celest_recovery_halo={'state':state,'sample':sample,'pulse':pulse}
unreal._celest_recovery_halo_loop=unreal.register_slate_post_tick_callback(tick)
actors.clear_actor_selection_set()
camera,_=editor.get_level_viewport_camera_info()
origin=recipient.get_actor_location()
view=unreal.Vector(camera.x-origin.x,camera.y-origin.y,0).normal()
camera=origin+view*270+unreal.Vector(0,0,145)
editor.set_level_viewport_camera_info(camera,unreal.MathLibrary.find_look_at_rotation(camera,origin+unreal.Vector(0,0,110)))
for command in ['DisableAllScreenMessages','ShowFlag.Billboard 0','ShowFlag.SelectionOutline 0']:
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),command)
unreal.log('[CelestRecovery] Halo clearance 8 cm above crown/helmet; 40 larger motes in five descending staggered layers, each drifting only 4-6 cm; pulse -0.4/+0.6 seconds.')
