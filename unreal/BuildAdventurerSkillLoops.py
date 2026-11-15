import unreal as u
from math import ceil
folder='/Game/Combat/Previews'
level=folder+'/L_AdventurerSkillLoops'
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assets=u.AssetToolsHelpers.get_asset_tools()
def load(path):
    asset=u.load_asset(path)
    assert asset,path
    return asset
base='/Game/Combat/Animations/Adventurer/'
idle=load(base+'Stances/A_Adventurer_Fight_SwordPose')
mesh=load('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
sword=load('/Game/Combat/Weapons/Adventurer/Draft/SM_AdventurerGreatsword')
rows=[
 (248,'Kreuzhieb','A_Great_Sword_Slash_2'),
 (251,'Blutender Schnitt','A_Standing_Melee_Attack_Backhand'),
 (106,'Sprungschlag','A_Great_Sword_Jump_Attack'),
 (249,'Rudelangriff','A_Great_Sword_Slide_Attack'),
 (126,'Wirbelnde Klinge','A_Great_Sword_High_Spin_Attack'),
]
clips=[load(base+'Candidates/'+key) for _,_,key in rows]
if u.EditorAssetLibrary.does_asset_exist(level):
    assert levels.load_level(level)
    assert not actors.get_all_level_actors()
else:
    assert levels.new_level(level)
editor.get_editor_world().get_world_settings().set_editor_property('default_game_mode',u.GameModeBase)
def spawn(cls,label,xyz,rot=None):
    a=actors.spawn_actor_from_class(cls,u.Vector(*xyz),rot or u.Rotator())
    a.set_actor_label(label)
    return a
floor=spawn(u.StaticMeshActor,'Boden',(0,0,-1))
floor.static_mesh_component.set_static_mesh(load('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(u.Vector(19,15,1))
light=spawn(u.DirectionalLight,'Vorschaulicht',(0,0,360),u.Rotator(pitch=-52,yaw=-35))
light.light_component.set_editor_property('intensity',5.)
for j,((number,label,key),clip) in enumerate(zip(rows,clips)):
    x=(2-j)*290
    body=spawn(u.SkeletalMeshActor,label,(x,0,-8))
    m=body.skeletal_mesh_component
    m.set_skeletal_mesh_asset(mesh)
    m.set_editor_property('disable_post_process_blueprint',True)
    m.override_animation_data(idle,True,False,0.,1.)
    u.CelestBreathingEditorLibrary.preview_animation_pose(m,idle,0.)
    w=spawn(u.StaticMeshActor,label+' - Schwert',(x,0,0))
    w.static_mesh_component.set_static_mesh(sword)
    w.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
    w.attach_to_component(m,'hand_r',u.AttachmentRule.SNAP_TO_TARGET,u.AttachmentRule.SNAP_TO_TARGET,u.AttachmentRule.KEEP_WORLD,False)
    w.set_actor_relative_location(u.Vector(-5.334180,.749573,-6.240226),False,False)
    w.set_actor_relative_rotation(u.Rotator(pitch=-7.139466,yaw=-89.655490,roll=-11.026072),False,False)
    tag=spawn(u.TextRenderActor,label+' - Name',(x,20,215),u.Rotator(yaw=90))
    tag.text_render.set_text(f'{number}  {label}')
    tag.text_render.set_world_size(18)
    tag.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    name=f'LS_AdventurerSkill_{number}'
    seq=load(folder+'/'+name) if u.EditorAssetLibrary.does_asset_exist(folder+'/'+name) else assets.create_asset(name,folder,u.LevelSequence,u.LevelSequenceFactoryNew())
    for binding in seq.get_bindings():
        binding.remove()
    seq.set_display_rate(u.FrameRate(60,1))
    attack_frames=ceil(clip.get_play_length()/1.5*60)
    start=15
    end=start+attack_frames
    total=end+15
    seq.set_playback_start(0)
    seq.set_playback_end(total)
    track=seq.add_possessable(body).add_track(u.MovieSceneSkeletalAnimationTrack)
    for anim,first,last,rate in [(idle,0,start+3,1.),(clip,start,end,1.5),(idle,end-12,total,1.)]:
        sec=track.add_section()
        params=sec.get_editor_property('params')
        params.set_editor_property('animation',anim)
        params.set_editor_property('play_rate',u.MovieSceneTimeWarpExtensions.make_time_warp(rate))
        sec.set_editor_property('params',params)
        sec.set_range(first,last)
    player=spawn(u.LevelSequenceActor,label+' - Schleife',(x,-280,0))
    player.set_sequence(seq)
    settings=player.get_editor_property('playback_settings')
    settings.set_editor_property('auto_play',True)
    count=settings.get_editor_property('loop_count')
    count.set_editor_property('value',-1)
    settings.set_editor_property('loop_count',count)
    player.set_editor_property('playback_settings',settings)
    assert u.EditorAssetLibrary.save_loaded_asset(seq,False)
    u.log(f'SKILL_LOOP {number} {key} {total} frames')
eye=u.Vector(0,1320,230)
editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(0,0,95)))
assert levels.save_current_level()
u.log('ADVENTURER_LOOPS_SAVED')


