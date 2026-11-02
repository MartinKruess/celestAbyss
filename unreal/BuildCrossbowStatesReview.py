"""Four selected crossbow states; preserve reviewed clips and existing weapon docks."""
from pathlib import Path
import json,math
import unreal
LEVEL='/Game/Combat/Previews/L_CrossbowStatesReview'
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if editor.get_game_world():raise RuntimeError('Stop gameplay before model review')
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):levels.load_level(LEVEL)
elif not levels.new_level(LEVEL):raise RuntimeError('Cannot create rifle comparison')
saved_docks={}
for existing in actors.get_all_level_actors():
    if existing.get_actor_label().startswith('Dummy crossbow - '):
        root=existing.get_editor_property('root_component')
        saved_docks[existing.get_actor_label().replace('06 Fire - reduced recoil','04 Fire - reduced recoil')]=(root.get_editor_property('relative_location'),root.get_editor_property('relative_rotation'))
for actor in actors.get_all_level_actors():
    if 'CrossbowStatesReview' in actor.tags:actors.destroy_actor(actor)
def spawn(cls,location,label):
    actor=actors.spawn_actor_from_class(cls,unreal.Vector(*location));actor.tags=['CrossbowStatesReview'];actor.set_actor_label(label);return actor
floor=spawn(unreal.StaticMeshActor,(0,525,-2),'Review floor');floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'));floor.set_actor_scale3d(unreal.Vector(15,15,1))
for yaw,intensity in [(-40,5),(140,3)]:
    light=spawn(unreal.DirectionalLight,(0,0,400),'Review light');light.set_actor_rotation(unreal.Rotator(pitch=-40,yaw=yaw),False);light.light_component.set_editor_property('intensity',intensity)
mesh_asset=unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
weapon_class=unreal.EditorAssetLibrary.load_blueprint_class('/Game/Combat/Weapons/Crossbows/Prototype/BP_PrototypeCrossbow')
def rotate(rotation,v):
    x,y,z,w=rotation.quaternion().to_tuple()
    tx,ty,tz=2*(y*v.z-z*v.y),2*(z*v.x-x*v.z),2*(x*v.y-y*v.x)
    return (v.x+w*tx+y*tz-z*ty,v.y+w*ty+z*tx-x*tz,v.z+w*tz+x*ty-y*tx)
# Bake a separate derivative with twenty percent of the source firing displacement.
source_fire=unreal.load_asset('/Game/Combat/Animations/Crossbow/ReferenceWork/A_RifleFire_FullPose_Review')
idle=unreal.load_asset('/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS')
full_path='/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Fire_Soft'
full=unreal.load_asset(full_path)
if full is None:
    full=unreal.EditorAssetLibrary.duplicate_asset(idle.get_path_name(),full_path)
    options=unreal.AnimPoseEvaluationOptions()
    frames=round(source_fire.get_play_length()*60)
    poses=[unreal.AnimPoseExtensions.get_anim_pose_at_time(source_fire,i/60.,options) for i in range(frames+1)]
    names=unreal.AnimPoseExtensions.get_bone_names(poses[0])
    ctl=full.get_editor_property('controller');ctl.open_bracket('Crossbow reduced recoil derivative',False)
    try:
        ctl.set_frame_rate(unreal.FrameRate(60,1),False);ctl.set_number_of_frames(unreal.FrameNumber(frames),False)
        tracks={str(n).lower() for n in full.get_editor_property('data_model_interface').get_bone_track_names()}
        for name in names:
            if str(name).lower() not in tracks:ctl.add_bone_curve(name,False)
            transforms=[unreal.AnimPoseExtensions.get_bone_pose(pose,name,unreal.AnimPoseSpaces.LOCAL) for pose in poses]
            base=transforms[0];qs=[];ps=[]
            for t in transforms:
                a=base.rotation.to_tuple();b=t.rotation.to_tuple()
                if sum(x*y for x,y in zip(a,b))<0:b=tuple(-x for x in b)
                q=[x*.8+y*.2 for x,y in zip(a,b)];length=math.sqrt(sum(x*x for x in q))
                qs.append(unreal.Quat(*(x/length for x in q)));ps.append(base.translation*.8+t.translation*.2)
            assert ctl.set_bone_track_keys(name,ps,qs,[t.scale3d for t in transforms],False)
    finally:ctl.close_bracket(False)
    unreal.EditorAssetLibrary.set_metadata_tag(full,'Celest.SourceAsset',source_fire.get_path_name())
    unreal.EditorAssetLibrary.set_metadata_tag(full,'Celest.RecoilScale','0.20 relative to first source firing pose; visual review pending')
    unreal.EditorAssetLibrary.save_loaded_asset(full,False)
rows=[]
stowed='/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Idle_Stowed'
if not unreal.EditorAssetLibrary.does_asset_exist(stowed):
    unreal.EditorAssetLibrary.duplicate_asset('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle',stowed)
configs=[('01 City - on back',stowed,0),
('02 Outside - drawn idle','/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Idle_Drawn',0),
('03 Run - Rifle','/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Rifle_Run',.1),
('04 Fire - reduced recoil',full_path,.06)]
for index,(name,path,time) in enumerate(configs):
    clip=unreal.load_asset(path);assert clip,path
    actor=spawn(unreal.SkeletalMeshActor,(0,index*210,0),'Crossbow - '+name)
    mesh=actor.skeletal_mesh_component;mesh.set_skeletal_mesh_asset(mesh_asset);mesh.set_editor_property('disable_post_process_blueprint',True)
    mesh.set_update_animation_in_editor(True);mesh.override_animation_data(clip,False,False,time,1)
    unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,time)
    right=mesh.get_socket_transform('hand_r',unreal.RelativeTransformSpace.RTS_WORLD)
    left=mesh.get_socket_transform('hand_l',unreal.RelativeTransformSpace.RTS_WORLD)
    palm=right.transform_location(unreal.Vector(7,0,0));support=left.transform_location(unreal.Vector(7,0,0))
    axis=support-palm;axis=axis/axis.length()
    up=unreal.Vector(0,0,1)-axis*axis.z;up=up/up.length()
    angle=math.atan2(5.,45.)
    rotation=unreal.MathLibrary.make_rot_from_x(axis*math.cos(angle)-up*math.sin(angle))
    bow=spawn(weapon_class,(0,0,0),'Dummy crossbow - '+name)
    bow.set_actor_rotation(rotation,False)
    grip=bow.grip_right.get_editor_property('relative_location')
    bow.set_actor_location(palm-unreal.Vector(*rotate(rotation,grip)),False,False)
    bow.attach_to_component(mesh,'hand_r',unreal.AttachmentRule.KEEP_WORLD,unreal.AttachmentRule.KEEP_WORLD,unreal.AttachmentRule.KEEP_WORLD,False)
    root=bow.get_editor_property('root_component')
    if index==0:
        bow.detach_from_actor(unreal.DetachmentRule.KEEP_WORLD,unreal.DetachmentRule.KEEP_WORLD,unreal.DetachmentRule.KEEP_WORLD)
        bow.attach_to_component(mesh,'spine_03',unreal.AttachmentRule.SNAP_TO_TARGET,unreal.AttachmentRule.SNAP_TO_TARGET,unreal.AttachmentRule.KEEP_WORLD,False)
        bow.set_actor_location(actor.get_actor_location()+unreal.Vector(0,-18,115),False,False)
        bow.set_actor_rotation(unreal.Rotator(pitch=60,yaw=0,roll=90),False)
    elif bow.get_actor_label() in saved_docks:
        location,rotation=saved_docks[bow.get_actor_label()]
        root.set_editor_property('relative_location',location);root.set_editor_property('relative_rotation',rotation)
    bow.set_draw_amount(1)
    gap=(bow.support_left.get_world_location()-support).length()
    rows.append({'asset':path,'clip':name,'seconds':clip.get_play_length(),'supportPalmGapCm':gap,'actor':actor.get_actor_label()})
eye=unreal.Vector(950,400,550);center=unreal.Vector(0,315,100)
editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,center))
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
Path('D:/Projects/celestAbyss/tmp/crossbow-states-review.json').write_text(json.dumps({'level':LEVEL,'rows':rows,'status':'four selected states; only Rifle Run retained; gameplay not bound'},indent=2),encoding='utf-8')
unreal.log('CROSSBOW_STATES_REVIEW_READY')
