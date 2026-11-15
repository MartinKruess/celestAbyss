import ast, copy, math, shutil, time, types
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve().parents[1]
assert Path(unreal.Paths.project_dir()).resolve() == root / 'tmp/DownloadedAnimationReview'
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()

r=types.ModuleType('contact_rig');r.math=math
tree=ast.parse((root/'unreal/GestureRig.py').read_text())
exec(compile(ast.Module(body=[n for n in tree.body if isinstance(n,ast.FunctionDef)],type_ignores=[]),'GestureRig-functions','exec'),r.__dict__)
opts=unreal.AnimPoseEvaluationOptions();opts.set_editor_property('should_retarget',False);opts.set_editor_property('evaluate_curves',False)

import json
import re

editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
V = unreal.Vector
idle = unreal.load_asset('/Game/Combat/Animations/Knight/Drafts/A_Knight_Idle_Draft')
mesh_asset = unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
assert idle and mesh_asset
sample = unreal.AnimPoseExtensions.get_anim_pose_at_time(idle,0.,opts)
r.names = [str(n) for n in unreal.AnimPoseExtensions.get_bone_names(sample)]
mesh = unreal.new_object(unreal.SkeletalMeshComponent)
mesh.set_skeletal_mesh_asset(mesh_asset)
r.parents = {n:str(mesh.get_parent_bone(n)) for n in r.names}
up = (0.,0.,1.)
rows = []

def sample_pose(clip, frame):
    p = unreal.AnimPoseExtensions.get_anim_pose_at_time(clip, frame/60., opts)
    return {n:r.packed(unreal.AnimPoseExtensions.get_bone_pose(p,n,unreal.AnimPoseSpaces.LOCAL)) for n in r.names}

def arm(pose, side, handle_point, blade_axis, face_axis):
    c = r.components(pose)
    upper, lower, hand = ('upperarm_'+side,'lowerarm_'+side,'hand_'+side)
    shoulder, elbow, wrist = (c[n]['p'] for n in (upper,lower,hand))
    index, pinky = (c[n+'_'+side]['p'] for n in ('index_01','pinky_01'))
    knuckles = r.mul(r.add(index,pinky),.5)
    old_face = r.sub(knuckles,wrist)
    old_axis = r.sub(index,pinky)
    old_basis = unreal.MathLibrary.make_rot_from_zy(V(*old_axis),V(*old_face)).quaternion().to_tuple()
    target_basis = unreal.MathLibrary.make_rot_from_zy(V(*blade_axis),V(*face_axis)).quaternion().to_tuple()
    swing = r.qmul(target_basis,r.inv(old_basis))
    grip_offset = r.mul(old_face,.75)
    target = r.sub(handle_point,r.rotate(swing,grip_offset))
    a,b = r.length(r.sub(elbow,shoulder)),r.length(r.sub(wrist,elbow))
    direction = r.unit(r.sub(target,shoulder))
    distance = r.length(r.sub(target,shoulder))
    assert abs(a-b)+.5 < distance < a+b-.2,(side,distance,a+b)
    outward = r.sub(shoulder,c['upperarm_'+('r' if side=='l' else 'l')]['p'])
    pole = r.add(r.unit(outward),(0.,0.,-.85))
    pole = r.unit(r.sub(pole,r.mul(direction,r.dot(pole,direction))))
    along = (a*a+distance*distance-b*b)/(2*distance)
    new_elbow = r.add(r.add(shoulder,r.mul(direction,along)),r.mul(pole,math.sqrt(a*a-along*along)))
    r.turn(pose,upper,r.between(r.sub(elbow,shoulder),r.sub(new_elbow,shoulder)))
    new = r.components(pose)
    r.turn(pose,lower,r.between(r.sub(new[hand]['p'],new[lower]['p']),r.sub(target,new[lower]['p'])))
    new = r.components(pose)
    pose[hand]['q'] = r.qmul(r.inv(new[lower]['q']),r.qmul(swing,c[hand]['q']))


unreal.EditorPythonScripting.set_keep_python_script_alive(True)
assets=unreal.EditorAssetLibrary
level='/Game/Combat/Previews/L_CrystalGreataxeFourStances'
assert not assets.does_asset_exist(level)
axe=unreal.load_asset('/Game/Combat/Weapons/CrystalGreataxe/Draft/SM_CrystalGreataxe')
assert axe
folder='/Game/Combat/Animations/CrystalGreataxe/Stances'
source_pose='/Game/Combat/Animations/Adventurer/Stances/A_Adventurer_'
labels=[('City','1  Stadt'),('Field','2  Ausserhalb'),('Prepare','3  Annaeherung'),('Fight','4  Kampfbereit')]
for key,label in labels:
    src=unreal.load_asset(source_pose+('Fight' if key=='Prepare' else key)+'_SwordPose')
    assert src
    pose=sample_pose(src,0)
    c=r.components(pose)
    right=r.unit(r.sub(c['upperarm_r']['p'],c['upperarm_l']['p']))
    right=r.unit((right[0],right[1],0.))
    forward=r.unit(r.cross(right,up))
    hip=c['pelvis']['p']
    if key in ('City','Field'):
        axis=r.unit(r.add(r.mul(right,.37),r.mul(up,.93)))
        center=r.add(r.add(hip,r.mul(forward,-20.)),r.mul(up,-12.))
        face=r.mul(forward,-1.)
        socket='spine_03'
    else:
        if key=='Prepare':
            axis=r.unit(r.add(r.add(r.mul(right,.92),r.mul(forward,.20)),r.mul(up,.34)))
            center=r.add(r.add(r.add(hip,r.mul(forward,31.)),r.mul(right,7.)),r.mul(up,14.))
        else:
            axis=r.unit(r.add(r.add(r.mul(right,.33),r.mul(forward,.27)),r.mul(up,.91)))
            center=r.add(r.add(r.add(hip,r.mul(forward,40.)),r.mul(right,5.)),r.mul(up,23.))
        arm(pose,'r',r.add(center,r.mul(axis,13.)),axis,r.mul(right,-1.))
        arm(pose,'l',r.sub(center,r.mul(axis,10.)),axis,right)
        c=r.components(pose)
        for marker,hand in [('ik_hand_l','hand_l'),('ik_hand_r','hand_r'),('ik_hand_gun','hand_r')]:
            if marker not in pose: continue
            parent=c[r.parents[marker]]
            pose[marker]['p']=r.rotate(r.inv(parent['q']),r.sub(c[hand]['p'],parent['p']))
            pose[marker]['q']=r.qmul(r.inv(parent['q']),c[hand]['q'])
        face=forward if key=='Prepare' else right
        socket='hand_r'
    name='A_CrystalGreataxe_'+key
    path=folder+'/'+name
    clip=unreal.load_asset(path) if assets.does_asset_exist(path) else assets.duplicate_asset(src.get_path_name(),path)
    assert clip
    if key in ('Prepare','Fight'):
        ctl=clip.get_editor_property('controller')
        tracks={str(n).lower() for n in clip.get_editor_property('data_model_interface').get_bone_track_names()}
        ctl.open_bracket('Crystal greataxe '+key,False)
        try:
            ctl.set_frame_rate(unreal.FrameRate(60,1),False)
            ctl.set_number_of_frames(unreal.FrameNumber(1),False)
            for bone in r.names:
                if bone.lower() not in tracks: ctl.add_bone_curve(bone,False)
                t=pose[bone]
                assert ctl.set_bone_track_keys(bone,[V(*t['p'])]*2,[unreal.Quat(*t['q'])]*2,[V(*t['s'])]*2,False),bone
        finally:
            ctl.close_bracket(False)
    assert assets.save_loaded_asset(clip,False)
    rows.append((key,label,clip,center,axis,face,socket,forward))

assert levels.new_level(level)
R=unreal.Rotator
def spawn(cls,pos,label):
    actor=actors.spawn_actor_from_class(cls,V(*pos))
    assert actor
    actor.set_actor_label(label)
    return actor
floor=spawn(unreal.StaticMeshActor,(0,0,-1),'Review floor')
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(V(24,18,1))
for pitch,yaw,intensity in [(-37,54,4.5),(-55,-145,2.5),(-27,-51,2.1)]:
    light=spawn(unreal.DirectionalLight,(0,0,320),'Review light')
    light.set_actor_rotation(R(pitch=pitch,yaw=yaw),False)
    light.light_component.set_editor_property('intensity',intensity)
manifest=[]
for i,(key,label,clip,center,axis,face,socket,forward) in enumerate(rows):
    x=(1.5-i)*182.
    yaw=-90-math.degrees(math.atan2(forward[1],forward[0]))
    if key in ('City','Field'): yaw+=148
    orientation=R(yaw=yaw)
    world_rotation=orientation.quaternion()
    figure=spawn(unreal.SkeletalMeshActor,(x,0,0),label)
    figure.set_actor_rotation(orientation,False)
    body=figure.skeletal_mesh_component
    body.set_skeletal_mesh_asset(mesh_asset)
    body.set_editor_property('disable_post_process_blueprint',True)
    body.override_animation_data(clip,False,False,0.,1.)
    unreal.CelestBreathingEditorLibrary.preview_animation_pose(body,clip,0.)
    location=V(x,0,0)+world_rotation.rotate_vector(V(*center))
    blade=spawn(unreal.StaticMeshActor,location.to_tuple(),label+' - Kristallaxt')
    component=blade.static_mesh_component
    component.set_static_mesh(axe)
    component.set_mobility(unreal.ComponentMobility.MOVABLE)
    component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    rotation=unreal.MathLibrary.make_rot_from_zy(world_rotation.rotate_vector(V(*axis)),world_rotation.rotate_vector(V(*face)))
    blade.set_actor_rotation(rotation,False)
    blade.attach_to_component(body,socket,unreal.AttachmentRule.KEEP_WORLD,unreal.AttachmentRule.KEEP_WORLD,unreal.AttachmentRule.KEEP_WORLD,False)
    tag=spawn(unreal.TextRenderActor,(x,-88,12),label+' - Beschriftung')
    tag.set_actor_rotation(R(yaw=-90),False)
    tag.text_render.set_text(label)
    tag.text_render.set_world_size(14.)
    tag.text_render.set_editor_property('horizontal_alignment',unreal.HorizTextAligment.EHTA_CENTER)
    manifest.append(dict(state=key,clip=clip.get_path_name(),socket=socket,position=list(component.get_editor_property('relative_location').to_tuple()),rotation=list(component.get_editor_property('relative_rotation').to_tuple())))
out=root/'unreal/ArtSource/Weapons/CrystalGreataxe/Review'
out.mkdir(exist_ok=True)
(root/'unreal/ArtSource/Weapons/CrystalGreataxe/stances.json').write_text(json.dumps(dict(level=level,states=manifest),indent=2)+'\n')
for command in ('r.EyeAdaptationQuality 0','ShowFlag.Billboard 0','ShowFlag.Grid 0'):
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),command)
views=[('Vier-Grundformen',(0,-410,150),(0,0,92)),('Axt-in-den-Haenden',(-170,-270,145),(-160,0,108))]
def camera(i):
    _,eye,focus=views[i]
    editor.set_level_viewport_camera_info(V(*eye),unreal.MathLibrary.find_look_at_rotation(V(*eye),V(*focus)))
camera(0)
assert levels.save_current_level()
state=dict(index=0,at=time.monotonic(),shot=False)
def tick(dt):
    if time.monotonic()-state['at']<2.0: return
    if not state['shot']:
        unreal.AutomationLibrary.take_high_res_screenshot(1680,950,str(out/(views[state['index']][0]+'.png')))
        state.update(shot=True,at=time.monotonic())
    elif state['index']+1<len(views):
        state.update(index=state['index']+1,shot=False,at=time.monotonic())
        camera(state['index'])
    else:
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log('[CrystalGreataxeStances] Saved four states and captured both views')
        unreal.SystemLibrary.quit_editor()
handle=unreal.register_slate_post_tick_callback(tick)
