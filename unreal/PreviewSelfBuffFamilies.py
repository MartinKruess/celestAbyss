"""Play the five self-buff VFX drafts on the unchanged physical gesture.

Editor-only review particles, not a runtime skill implementation. Shared meshes
and instanced pools keep the preview bounded; no damage, buffs or input locks.
"""
import importlib.util
import math
from pathlib import Path
import unreal

editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if editor.get_game_world():raise RuntimeError('Stop PIE before reviewing buff effects.')
for name in ('_celest_self_buff_tick','_celest_self_buff_review','_celest_buff_gallery_tick'):
    old=getattr(unreal,name,None)
    if old:
        try:unreal.unregister_slate_post_tick_callback(old)
        except Exception:pass
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
world=editor.get_editor_world()
existing=actors.get_all_level_actors()
character=next((a for a in existing if a.get_actor_label()=='Self buff draft - editor preview only'),None)
if not character:raise RuntimeError('Open PreviewSelfBuffGesture.py first; this review reuses its separate level.')
for a in existing:
    if a.get_actor_label().startswith('Self buff ring segment'):
        a.set_is_temporarily_hidden_in_editor(True)
    if a.get_actor_label() in ('Self buff family renderer','Self buff family title'):
        actors.destroy_actor(a)
character.set_actor_location(unreal.Vector(0,0,0),False,False)
component=character.skeletal_mesh_component
animation=unreal.load_asset('/Game/Combat/Animations/Prototypes/A_SelfBuffGather_Draft')
component.set_animation(animation)
component.set_update_animation_in_editor(True)
component.play(False);component.set_play_rate(0.)

spec=importlib.util.spec_from_file_location('celest_self_buff_families',Path(__file__).with_name('SelfBuffEffects.py'))
fx=importlib.util.module_from_spec(spec);spec.loader.exec_module(fx)
renderer_class=unreal.EditorAssetLibrary.load_blueprint_class('/Game/Combat/SelfBuffs/Drafts/BP_SelfBuffReviewRenderer')
renderer=actors.spawn_actor_from_class(renderer_class,unreal.Vector(0,0,0))
renderer.set_actor_label('Self buff family renderer')
renderer.set_actor_location(unreal.Vector(0,0,0),False,False)
renderer.set_actor_rotation(unreal.Rotator(0,0,0),False)
renderer.set_actor_scale3d(unreal.Vector(1,1,1))
components={str(c.get_name()).replace('_GEN_VARIABLE',''):c for c in renderer.get_components_by_class(unreal.InstancedStaticMeshComponent)}
if set(components)!= {'Core','Halo','Glow','Star','Wisp'}:raise RuntimeError('Unexpected renderer components '+str(list(components)))
materials={}
empty=unreal.Transform(location=unreal.Vector(0,0,-1000),scale=unreal.Vector(0,0,0))
for name,c in components.items():
    c.clear_instances()
    count=fx.MAX_BEAMS if name in ('Core','Halo') else fx.MAX_CARDS
    c.add_instances([empty]*count,False,False,False)
    materials[name]=c.create_dynamic_material_instance(0)

pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(animation,0.,unreal.AnimPoseEvaluationOptions())
pr=unreal.AnimPoseExtensions.get_bone_pose(pose,'upperarm_r',unreal.AnimPoseSpaces.WORLD).translation
pl=unreal.AnimPoseExtensions.get_bone_pose(pose,'upperarm_l',unreal.AnimPoseSpaces.WORLD).translation
rx,ry=pr.x-pl.x,pr.y-pl.y
norm=math.hypot(rx,ry)
right=unreal.Vector(rx/norm,ry/norm,0)
forward=unreal.Vector(right.y,-right.x,0)
up=unreal.Vector(0,0,1)
def wp(p):return right*p[0]+forward*p[1]+up*p[2]
def lp(p):return (p.x*right.x+p.y*right.y,p.x*forward.x+p.y*forward.y,p.z)
camera_positions=[forward*315+right*(-105)+up*153,right*330+up*145,forward*15+up*400]
def camera(index):
    pos=camera_positions[index]
    editor.set_level_viewport_camera_info(pos,unreal.MathLibrary.find_look_at_rotation(pos,unreal.Vector(0,0,108)))
camera(0)
title=actors.spawn_actor_from_class(unreal.TextRenderActor,unreal.Vector(0,0,215))
title.set_actor_label('Self buff family title')
title.set_actor_location(unreal.Vector(0,0,215),False,False)
title.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(unreal.Vector(0,0,215),camera_positions[0]),False)
text=title.text_render
text.set_world_size(10.)
text.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
text.set_text_render_color(unreal.Color(230,230,230,255))
actors.clear_actor_selection_set()
for command in ('r.EyeAdaptationQuality 0','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0','r.BloomQuality 5'):
    unreal.SystemLibrary.execute_console_command(world,command)

unreal._celest_buff_gallery={'time':0.,'speed':1.,'style':None,'freeze':None,'view':0,'cycles_per_style':2}
state=unreal._celest_buff_gallery

def batches(frame,camera_position):
    result={name:[] for name in components}
    for a,b,width in frame.beams:
        a,b=wp(a),wp(b)
        d=b-a
        size=math.sqrt(d.x*d.x+d.y*d.y+d.z*d.z)
        if size<.001:continue
        rot=unreal.MathLibrary.make_rot_from_z(d)
        mid=(a+b)*.5
        if state.get('flat_ribbons'):
            rot=unreal.MathLibrary.make_rot_from_zx(d,unreal.Vector(d.y,-d.x,0))
            core_scale=unreal.Vector(width*2/100,.10/100,size*1.03/100)
            halo_scale=unreal.Vector(width*6/100,.14/100,size*1.05/100)
        else:
            core_scale=unreal.Vector(width*2/100,width*2/100,size/100)
            halo_scale=unreal.Vector(width*8/100,width*8/100,size/100)
        result['Core'].append(unreal.Transform(location=mid,rotation=rot,scale=core_scale))
        result['Halo'].append(unreal.Transform(location=mid,rotation=rot,scale=halo_scale))
    for name,items in [('Glow',frame.glows),('Star',frame.stars)]:
        for item in items:
            p,size=item[:2]
            if len(item)>2:size*=math.sqrt(item[2])
            position=wp(p)
            rot=unreal.MathLibrary.make_rot_from_z(camera_position-position)
            result[name].append(unreal.Transform(location=position,rotation=rot,scale=unreal.Vector(size/100,size/100,1)))
    for p,dimensions,seed,strength in frame.wisps:
        position=wp(p)
        rot=unreal.MathLibrary.make_rot_from_z(camera_position-position)
        result['Wisp'].append(unreal.Transform(location=position,rotation=rot,
            scale=unreal.Vector(dimensions[0]/100*strength,dimensions[1]/100,1)))
    return result

def tick(delta):
    state['time']+=min(delta,.05)*state['speed']
    cycle=state.get('cycle',1.65)
    index=int(state['time']/(cycle*state['cycles_per_style']))%len(fx.STYLES)
    style=state['style'] or fx.STYLES[index]
    phase=state['time']%cycle
    age=phase-.16 if state['freeze'] is None else state['freeze']
    body_time=state.get('body_pose_time')
    component.set_position(body_time if body_time is not None else (min(1.,phase) if state['freeze'] is None else min(1.,age+.16)),False)
    if getattr(tick,'last_style',None)!=style:
        preset=fx.PRESETS[style]
        tint=unreal.LinearColor(*preset['tint'],1.)
        halo=unreal.LinearColor(*preset['halo'],1.)
        for name,m in materials.items():
            m.set_vector_parameter_value('Tint',halo if name=='Halo' else tint)
            m.set_scalar_parameter_value('Fade',.12 if name=='Halo' else .55 if name=='Wisp' else .85)
        text.set_text(preset['label'])
        tick.last_style=style
    if getattr(tick,'last_view',None)!=state['view']:
        camera(state['view']);tick.last_view=state['view']
    anchors={key:lp(component.get_socket_location(bone)) for key,bone in
        [('chest','spine_03'),('pelvis','pelvis'),('hand_r','hand_r'),('hand_l','hand_l'),('foot_r','foot_r'),('foot_l','foot_l')]}
    frame=fx.sample(style,age,anchors)
    batch=batches(frame,camera_positions[state['view']])
    for name,transforms in batch.items():
        capacity=fx.MAX_BEAMS if name in ('Core','Halo') else fx.MAX_CARDS
        transforms.extend([empty]*(capacity-len(transforms)))
        if not components[name].batch_update_instances_transforms(0,transforms,False,True,True):
            raise RuntimeError('Instance update failed: '+name)
        if name=='Star' and state.get('particle_opacity_data'):
            for i,item in enumerate(frame.stars):
                alpha=item[2] if len(item)>2 else 1.
                components[name].set_custom_data_value(i,0,alpha,i==len(frame.stars)-1)
        materials[name].set_scalar_parameter_value('Age',max(0,age))

tick(0.)
unreal._celest_buff_gallery_tick=unreal.register_slate_post_tick_callback(tick)
unreal.log('[CelestSelfBuff] Five-family carousel ready at real speed. Original physical animation untouched. No gameplay binding.')
