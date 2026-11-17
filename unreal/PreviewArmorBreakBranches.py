"""Loop the red spectral shield draft in an isolated editor, outside gameplay."""
import json, math, time, random
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'tmp/DownloadedAnimationReview').resolve()
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert not editor.get_game_world()
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
level_path='/Game/Combat/Previews/L_ArmorBreak_Draft_'+str(time.time_ns())
assert level.new_level(level_path)
level.editor_set_viewport_realtime(True)
level.editor_set_game_view(True)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
dest='/Game/Combat/VFX/ArmorBreak/GlassV7'
manifest=json.loads((root/'unreal/ArtSource/VFX/ArmorBreakGlassV7/fragments.json').read_text())
def spawn(cls,p,label):
    a=actors.spawn_actor_from_class(cls,unreal.Vector(*p));a.set_actor_label(label);return a
def static(path,p,label):
    a=spawn(unreal.StaticMeshActor,p,label);c=a.static_mesh_component
    c.set_static_mesh(unreal.load_asset(path));c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION);c.set_cast_shadow(False)
    return a,c
floor,c=static('/Engine/BasicShapes/Plane',(0,0,-2),'Draft floor');floor.set_actor_scale3d(unreal.Vector(20,20,1))
key=spawn(unreal.DirectionalLight,(100,-200,450),'Key light');key.set_actor_rotation(unreal.Rotator(pitch=-45,yaw=-30),False);key.light_component.set_editor_property('intensity',2.5)
fill=spawn(unreal.DirectionalLight,(-200,200,300),'Fill light');fill.set_actor_rotation(unreal.Rotator(pitch=-25,yaw=140),False);fill.light_component.set_editor_property('intensity',1.2);key.light_component.set_editor_property('forward_shading_priority',1)
target=spawn(unreal.SkeletalMeshActor,(-65,0,0),'Target silhouette')
body=target.skeletal_mesh_component;body.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'))
body.set_editor_property('disable_post_process_blueprint',True)
idle=unreal.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle')
unreal.CelestBreathingEditorLibrary.preview_animation_pose(body,idle,0.)
target.set_actor_rotation(unreal.Rotator(yaw=90),False)
fragments=[]
rows=list(manifest['fragments'])
chip_rng=random.Random(419)
for i in range(18):
    row=dict(rows[(i*7)%len(manifest['fragments'])]);row.update(center=[0,chip_rng.uniform(-24,12),chip_rng.uniform(-60,-30)],chip=False,seed=chip_rng.random(),dust=True,smallScale=chip_rng.uniform(.10,.23))
    rows.append(row)
for i,row in enumerate(rows):
    a,c=static(dest+'/'+row['name'],(0,row['center'][1],110+row['center'][2]),'Armor glass %02d'%i)
    m=[c.create_dynamic_material_instance(slot,c.get_material(slot)) for slot in range(c.get_num_materials())]
    fragments.append((a,c,m,row))
rim,rim_component=static(dest+'/SM_ArmorGlass_Rim',(.1,0,110),'Spectral shield perimeter')
rim_materials=[rim_component.create_dynamic_material_instance(slot,rim_component.get_material(slot)) for slot in range(rim_component.get_num_materials())]
def text(label,z,size,color):
    a=spawn(unreal.TextRenderActor,(0,0,z),label);c=a.text_render
    c.set_text(label);c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER);c.set_world_size(size);c.set_text_render_color(color)
    a.set_actor_rotation(unreal.Rotator(yaw=-25),False)
    return c
title=text('RUESTUNGSBRECHER',230,15,unreal.Color(255,165,150,255))
caption=text('Spektralschild',207,10,unreal.Color(245,215,205,255))
label=text('ZIEL / MONSTER',178,11,unreal.Color(155,205,255,255))
label.get_owner().set_actor_location(unreal.Vector(-65,135,178),False,False)
contacts=[42/60/1.3,90/60/1.3,144/60/1.3]
camera_center=unreal.Vector(0,0,116)
camera=unreal.Vector(260,-110,150)
editor.set_level_viewport_camera_info(camera,unreal.MathLibrary.find_look_at_rotation(camera,camera_center))
for cmd in ['r.EyeAdaptationQuality 0','ShowFlag.Billboard 0','ShowFlag.Grid 0','r.BloomQuality 5','DisableAllScreenMessages']:
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),cmd)

def update(t,blue=False):
    tint=unreal.LinearColor(.015,.24,1,1) if blue else unreal.LinearColor(1,.035,.015,1)
    title.set_text('BLAU - RUNENSTUDIE' if blue else 'RUESTUNGSBRECHER')
    phase=sum(t>=h for h in contacts)
    pulse=max([math.exp(-(t-h)*22) if t>=h else 0 for h in contacts])
    appear=min(1.,max(0.,t/.18))
    names=['Spektralschild','Erster Treffer - Risse','Zweiter Treffer - Bruch','Dritter Treffer - Zersplittern']
    caption.set_text(names[phase])
    for i,(a,c,m,row) in enumerate(fragments):
        _,y,z=row['center'];seed=row['seed']
        broken_at=contacts[2]+(.02 if z<-43 else .09+seed*.06)
        age=max(0.,t-broken_at)
        broken=t>=broken_at
        crack=1. if phase==3 else 0.
        opacity=appear*(max(0.,1.-age/1.05) if broken else 1.)
        if row.get('dust') and not broken:opacity=0.
        c.set_visibility(opacity>.001)
        for material in m:
            material.set_vector_parameter_value('Tint',tint)
            material.set_scalar_parameter_value('RuneSet',1. if blue else 0.)
            material.set_scalar_parameter_value('DamageStage',float(phase))
            material.set_scalar_parameter_value('HitAge',max(0.,t-contacts[phase-1]) if phase else 0.)
            material.set_scalar_parameter_value('Crack',crack)
            material.set_scalar_parameter_value('Pulse',pulse)
            material.set_scalar_parameter_value('Opacity',opacity)
        if broken:
            # Explosive impulse, very light drag, no heavy falling-glass arc.
            distance=(1-math.exp(-age*2.1))/2.1
            radial=max(16.,math.hypot(y,z+43))
            speed=150+seed*180
            x=distance*(70+seed*180)
            dy=distance*(y/radial*speed+math.sin(seed*31)*42)
            dz=distance*(-(100+seed*110) if z<-43 else (z+43)/radial*speed*.45+25)-12*age*age
            a.set_actor_location(unreal.Vector(x,y+dy,110+z+dz),False,False)
            a.set_actor_rotation(unreal.Rotator(pitch=age*(seed-.5)*290,yaw=age*(seed-.3)*210,roll=age*(seed-.6)*380),False)
            scale=row.get('smallScale',1.)
            a.set_actor_scale3d(unreal.Vector(scale,scale*max(.85,1-age*.08),scale*max(.85,1-age*.08)))
        else:
            gap=0.
            bulge=0
            a.set_actor_location(unreal.Vector(bulge,y*(1+gap),110+z*(1+gap)),False,False)
            a.set_actor_rotation(unreal.Rotator(),False)
            a.set_actor_scale3d(unreal.Vector(1,1-gap,1-gap))
    rim_component.set_visibility(False)
    for material in rim_materials:
        material.set_scalar_parameter_value('Crack',1.)
        material.set_scalar_parameter_value('Opacity',appear)
        material.set_scalar_parameter_value('Pulse',pulse)

update(.25)
assert level.save_current_level()
capture='-ArmorBreakCapture' in unreal.SystemLibrary.get_command_line()
output=root/'tmp/armor-break-draft/review-branch-red-final';output.mkdir(parents=True,exist_ok=True)
shots=[(.30,'00-intact'),(.78,'01-first-branches'),(1.48,'02-widened-branches'),(1.89,'03-downward-fracture'),(2.12,'04-shatter'),(.78,'05-first-close'),(1.48,'06-second-close')]
state={'born':time.monotonic(),'index':0,'at':time.monotonic(),'shot':False}
def tick(delta):
    now=time.monotonic()
    if capture:
        t,name=shots[state['index']];update(t,'blue' in name)
        if 'close' in name:
            close=unreal.Vector(195,-8,122)
            editor.set_level_viewport_camera_info(close,unreal.MathLibrary.find_look_at_rotation(close,camera_center))
        if name=='06-top':
            top=unreal.Vector(120,-8,355)
            editor.set_level_viewport_camera_info(top,unreal.MathLibrary.find_look_at_rotation(top,camera_center))
        if name=='05-thickness-side':
            side=unreal.Vector(150,-330,155)
            editor.set_level_viewport_camera_info(side,unreal.MathLibrary.find_look_at_rotation(side,camera_center))
        if not state['shot'] and now-state['at']>1.2:
            state.update(shot=True,at=now)
            unreal.AutomationLibrary.take_high_res_screenshot(1100,800,str(output/(name+'.png')))
        elif state['shot'] and (output/(name+'.png')).exists() and now-state['at']>1.5:
            if state['index']+1<len(shots):state.update(index=state['index']+1,at=now,shot=False)
            else:
                unreal.unregister_slate_post_tick_callback(unreal._armor_break_tick)
                (output/'review.json').write_text(json.dumps(dict(contacts=contacts,fragments=len(fragments),isolatedDraft=True,gameplayBound=False),indent=2))
                unreal.SystemLibrary.quit_editor()
    else:
        # A short intact hold, then the actual three-contact cadence, followed by a rest.
        elapsed=now-state['born']
        blue=False
        t=max(0.,elapsed%4.6-.45)
        update(t,blue)
        level.editor_invalidate_viewports()
unreal._armor_break_tick=unreal.register_slate_post_tick_callback(tick)
unreal.log('[ArmorBreakDraft] Preview running: intact, cracks, chips, glass shatter. Gameplay untouched.')
